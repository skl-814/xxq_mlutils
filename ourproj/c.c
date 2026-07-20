#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

#include "raylib.h"
// #include "tinyfiledialogs.h"

#include "dataset.h"
#include "matrix.h"
#include "plot.h"
#include "regression.h"
#include "smath.h"

/* ===== Config ===== */

const int maxcount = 10000;
const int mineral_dim = 12+1;
const int n_features = mineral_dim - 2; // 11

const iVec2 winsize = {1400, 900};
const int tabbar_height = 54;
const int sidebar_width = 360;

/* ===== Scene IDs ===== */

typedef enum {
    SCENE_COVER = 0,
    SCENE_DATA,
    SCENE_TRAIN,
    SCENE_PREDICT,
    SCENE_ABOUT,
    SCENE_COUNT
} SceneId;

/* ===== Global App State ===== */

typedef enum {
    TS_IDLE = 0,
    TS_SEARCHING,
    TS_RETRAINING,
    TS_DONE
} TrainStatus;

typedef struct {
    // loaded data
    Dataset ds;
    linear_Nd_model model;
    norm_info nconf;
    row_statistics_info* rownorminfos;

    // trained flag + best hyperparams
    TrainStatus train_status;
    double best_alpha;
    double best_lambda;
    double best_mse;

    // training progress (for visualization)
    double* loss_history;
    size_t loss_count;
    size_t loss_capacity;

    // search state (for per-frame incremental training)
    Dataset search_ds;
    int search_ai, search_li, search_rp;
    double search_mse_acc;
    int search_total;
    char search_status[128];

    // data plot dimension select (which two features to show)
    int plot_col_x;
    int plot_col_y;

    // prediction input
    double pred_input[11];
    int pred_focus;
    double pred_result;
    int pred_done;

    // data file path
    char data_filename[1024];
    size_t actual_lines;

    // font
    Font font;
} AppState;

/* ===== CSV Reader (same as b.c) ===== */

size_t getfilelines(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (file == NULL) {
        perror("fopen");
        return 0;
    }
    size_t i = 0;
    char buf[4096];
    while (!feof(file) && fgets(buf, 4095, file)) {
        i++;
    }
    fclose(file);
    return i;
}

size_t readcsv_mineraldataset(const char* filename, Dataset* dataset) {
    const int dim = mineral_dim;
    FILE* file = fopen(filename, "r");
    if (file == NULL) {
        perror("fopen");
        exit(-1);
    }

    char linebuf[256];
    fgets(linebuf, sizeof(linebuf), file);

    double id, Hardness,
           allelectrons_Total, density_Total, allelectrons_Average,
           val_e_Average, atomicweight_Average, ionenergy_Average,
           el_neg_chi_Average, R_vdw_element_Average, R_cov_element_Average,
           zaratio_Average, density_Average;

    size_t i = 0;
    double data_arr[dim];
    while (!feof(file) && i < maxcount) {
        if (fgets(linebuf, sizeof(linebuf), file) == NULL) break;

        int st = sscanf(linebuf, "%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf",
                        &id, &Hardness,
                        &allelectrons_Total, &density_Total, &allelectrons_Average,
                        &val_e_Average, &atomicweight_Average, &ionenergy_Average,
                        &el_neg_chi_Average, &R_vdw_element_Average, &R_cov_element_Average,
                        &zaratio_Average, &density_Average);

        if (st != dim) {
            printf("Debug: error parse csv file: expect read %d rows but get %d rows\n", dim + 1, st);
            continue;
        }
        data_arr[0] = id;
        data_arr[1] = Hardness;
        data_arr[2] = allelectrons_Total;
        data_arr[3] = density_Total;
        data_arr[4] = allelectrons_Average;
        data_arr[5] = val_e_Average;
        data_arr[6] = atomicweight_Average;
        data_arr[7] = ionenergy_Average;
        data_arr[8] = el_neg_chi_Average;
        data_arr[9] = R_vdw_element_Average;
        data_arr[10] = R_cov_element_Average;
        data_arr[11] = zaratio_Average;
        data_arr[12] = density_Average;

        st = vMatrix_line_from_arr(dataset->data, data_arr + 2, i);
        if (st != dim - 2) {
            printf("Debug: error set line of dataset.data (vMatrix_line_from_arr() failed)\n");
            continue;
        }
        dataset->target.y_reg[i] = data_arr[1];
        i++;
    }

    printf("Info: read %zu lines\n\tsuccessfully loaded the data\n\n", i);
    fclose(file);
    return i;
}

/* ===== Evaluation helpers ===== */

double calc_mse_carr(const double* a, const double* b, const size_t count) {
    double s = 0.0;
    for (size_t i = 0; i < count; i++) {
        s += (a[i] - b[i]) * (a[i] - b[i]);
    }
    return s / count;
}

double calc_r2_carr(const double* y_true, const double* y_pred, const size_t count) {
    double y_bar = 0.0;
    for (size_t i = 0; i < count; i++) y_bar += y_true[i];
    y_bar /= count;
    double ss_res = 0.0, ss_tot = 0.0;
    for (size_t i = 0; i < count; i++) {
        ss_res += (y_true[i] - y_pred[i]) * (y_true[i] - y_pred[i]);
        ss_tot += (y_true[i] - y_bar) * (y_true[i] - y_bar);
    }
    return 1.0 - ss_res / (ss_tot + 1e-12);
}

double compute_lambda_max(const Dataset ds, double alpha) {
    const size_t n = ds.data.shape.lines;
    const size_t p = ds.data.shape.rows;
    double y_bar = 0.0;
    for (size_t i = 0; i < n; i++) y_bar += ds.target.y_reg[i];
    y_bar /= n;
    double lambda_max = 0.0;
    for (size_t j = 0; j < p; j++) {
        double sum_xy = 0.0;
        for (size_t i = 0; i < n; i++) {
            sum_xy += vMatrix_get(ds.data, (Mposition){i, j}) * (ds.target.y_reg[i] - y_bar);
        }
        double val = fabs(sum_xy) / (double)n;
        if (val > lambda_max) lambda_max = val;
    }
    double effective_alpha = (alpha < 0.01) ? 0.01 : alpha;
    return lambda_max / effective_alpha * 1.01;
}

void generate_lambda_sequence(double* lambdas, size_t n, double lambda_max, double ratio) {
    double lambda_min = lambda_max * ratio;
    for (size_t i = 0; i < n; i++) {
        double t = (double)i / (double)(n - 1);
        lambdas[i] = lambda_max * pow(lambda_min / lambda_max, t);
    }
}

/* ===== UI Helpers ===== */

void draw_button(const char* text, Rectangle bounds, Color normal, Color hover, Color text_col, Font f) {
    bool hov = CheckCollisionPointRec(GetMousePosition(), bounds);
    DrawRectangleRec(bounds, hov ? hover : normal);
    DrawRectangleLinesEx(bounds, 1, (Color){60, 60, 60, 255});
    Vector2 ts = MeasureTextEx(f, text, 18, 1.0);
    DrawTextEx(f, text,
        (Vector2){bounds.x + (bounds.width - ts.x) / 2,
                  bounds.y + (bounds.height - ts.y) / 2},
        18, 1.0, text_col);
}

int button_clicked(Rectangle bounds) {
    return CheckCollisionPointRec(GetMousePosition(), bounds) && IsMouseButtonReleased(MOUSE_LEFT_BUTTON);
}

void draw_label(const char* text, float x, float y, Color col, Font f) {
    DrawTextEx(f, text, (Vector2){x, y}, 18, 1.0, col);
}

void draw_label_sz(const char* text, float x, float y, float sz, Color col, Font f) {
    DrawTextEx(f, text, (Vector2){x, y}, sz, 1.0, col);
}

/* ===== UI: Nav Bar ===== */

void draw_nav_bar(SceneId* current, Font f) {
    Rectangle bar = {0, 0, winsize.x, tabbar_height};
    DrawRectangleRec(bar, (Color){45, 45, 50, 255});

    const char* names[SCENE_COUNT] = {
        "Home", "Data View", "Train", "Predict", "About"
    };

    float bw = winsize.x / (float)SCENE_COUNT;
    for (int i = 0; i < SCENE_COUNT; i++) {
        Rectangle btn = {i * bw, 0, bw, tabbar_height};
        bool hov = CheckCollisionPointRec(GetMousePosition(), btn);
        Color bg = (i == *current)
                       ? (Color){80, 120, 210, 255}
                       : (hov ? (Color){70, 70, 80, 255} : (Color){45, 45, 50, 255});
        DrawRectangleRec(btn, bg);
        Vector2 ts = MeasureTextEx(f, names[i], 16, 1.0);
        DrawTextEx(f, names[i],
            (Vector2){btn.x + (btn.width - ts.x) / 2,
                      btn.y + (btn.height - ts.y) / 2},
            16, 1.0, RAYWHITE);
        if (hov && IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
            *current = (SceneId)i;
        }
    }
}

/* ===== Scene: Cover ===== */

void scene_cover_draw(AppState* state) {
    Font f = state->font;
    const char* title = "Elastic Net - Mohs Hardness Predictor";
    Vector2 ts = MeasureTextEx(f, title, 40, 1.0);
    DrawTextEx(f, title,
        (Vector2){(winsize.x - ts.x) / 2, 180}, 40, 1.0, BLACK);

    const char* sub = "Machine Learning for Mineral Hardness Prediction";
    Vector2 ss = MeasureTextEx(f, sub, 20, 1.0);
    DrawTextEx(f, sub,
        (Vector2){(winsize.x - ss.x) / 2, 250}, 20, 1.0, DARKGRAY);

    const char* info = "Use coordinate descent for elastic net regularized regression";
    DrawTextEx(f, info,
        (Vector2){(winsize.x - MeasureTextEx(f, info, 16, 1.0).x) / 2, 300},
        16, 1.0, GRAY);

    const char* hint = "Navigate using the tabs above";
    DrawTextEx(f, hint,
        (Vector2){(winsize.x - MeasureTextEx(f, hint, 16, 1.0).x) / 2, 360},
        16, 1.0, LIGHTGRAY);

    if (state->train_status == TS_DONE) {
        char buf[128];
        sprintf(buf, "Model trained: alpha = %.4f, lambda = %.6f, MSE = %.4f",
                state->best_alpha, state->best_lambda, state->best_mse);
        DrawTextEx(f, buf,
            (Vector2){(winsize.x - MeasureTextEx(f, buf, 18, 1.0).x) / 2, 440},
            18, 1.0, GREEN);
    }
}

/* ===== Scene: Data View ===== */

void scene_data_draw(AppState* state) {
    Font f = state->font;
    const iVec2 plot_pos = {20, tabbar_height + 20};
    const iVec2 plot_sz = {winsize.x - sidebar_width - 50, winsize.y - tabbar_height - 130};

    const size_t n = state->ds.data.shape.lines;

    if (n == 0) {
        draw_label_sz("No data loaded. Go to Train tab and start training.", 20, tabbar_height + 20, 20, GRAY, f);
        return;
    }

    // convert two selected columns to LVector2 for plotting
    LVector2 points = {
        (Vec2*)calloc(n, sizeof(Vec2)),
        n
    };
    if (points.vector) {
        vMatrix_row_to_LVector2(state->ds.data, &points, state->plot_col_x, state->plot_col_y);
        Uiconfig uiconf = {0};
        uiconf.font = f;
        PlotScatter(points, plot_pos, plot_sz,
                          "Feature Data (normalized)",
                          "Feature", "Feature",
                          uiconf);
        free(points.vector);
    }

    // sidebar: feature selector
    int sx = winsize.x - sidebar_width;
    int sy = tabbar_height + 20;

    draw_label_sz("Feature Selection", sx, sy, 18, BLACK, f);
    sy += 30;

    draw_label("X axis:", sx + 10, sy, DARKGRAY, f);
    sy += 22;
    char buf[64];
    sprintf(buf, "col %d  [<- / ->]", state->plot_col_x);
    draw_label(buf, sx + 10, sy, BLUE, f);
    if (button_clicked((Rectangle){sx + 10, sy - 2, 100, 24}) ||
        IsKeyPressed(KEY_LEFT)) {
        state->plot_col_x = (state->plot_col_x - 1 + n_features) % n_features;
    }
    sy += 30;

    draw_label("Y axis:", sx + 10, sy, DARKGRAY, f);
    sy += 22;
    sprintf(buf, "col %d  [<- / ->]", state->plot_col_y);
    draw_label(buf, sx + 10, sy, BLUE, f);
    if (button_clicked((Rectangle){sx + 10, sy - 2, 100, 24}) ||
        IsKeyPressed(KEY_RIGHT)) {
        state->plot_col_y = (state->plot_col_y + 1) % n_features;
    }
    sy += 40;

    draw_label("Data info:", sx + 10, sy, DARKGRAY, f);
    sy += 22;
    sprintf(buf, "samples:  %zu", n);
    draw_label(buf, sx + 10, sy, BLACK, f);
    sy += 22;
    sprintf(buf, "features: %d", n_features);
    draw_label(buf, sx + 10, sy, BLACK, f);
    sy += 22;
    sprintf(buf, "target:   Mohs Hardness");
    draw_label(buf, sx + 10, sy, BLACK, f);
    sy += 22;
    if (state->train_status == TS_DONE) {
        sprintf(buf, "model: alpha=%.4f lambda=%.6f", state->best_alpha, state->best_lambda);
        draw_label(buf, sx + 10, sy, GREEN, f);
    }
}

/* ===== Scene: Train ===== */

void scene_train_draw(AppState* state) {
    Font f = state->font;
    int panel_x = 30;
    int panel_y = tabbar_height + 30;
    int panel_w = winsize.x - 60;
    int panel_h = winsize.y - tabbar_height - 70;

    // draw a card-like background
    DrawRectangleRounded((Rectangle){panel_x, panel_y, panel_w, panel_h}, 0.04, 4, (Color){245, 245, 250, 255});
    DrawRectangleLinesEx((Rectangle){panel_x, panel_y, panel_w, panel_h}, 1, (Color){200, 200, 210, 255});

    // left side: controls
    int lx = panel_x + 30;
    int ly = panel_y + 30;

    draw_label_sz("Training Controls", lx, ly, 22, BLACK, f);
    ly += 40;

    // data status
    const size_t n = state->ds.data.shape.lines;
    char buf[256];
    sprintf(buf, "Dataset: %zu samples, %d features", n, n_features);
    draw_label(buf, lx, ly, DARKGRAY, f);
    ly += 30;

    // load / reload
    Rectangle load_btn = {lx, ly, 200, 36};
    draw_button("Load / Reload Data", load_btn,
                (Color){60, 100, 200, 255}, (Color){80, 130, 230, 255}, RAYWHITE, f);
    if (button_clicked(load_btn)) {
        // re-read CSV
        size_t lines = getfilelines(state->data_filename);
        Dataset_init(&state->ds, (Mshape){lines - 1, n_features}, TASK_REGRESSION, (LabelTable){0});
        readcsv_mineraldataset(state->data_filename, &state->ds);
        state->actual_lines = state->ds.data.shape.lines;

        // re-alloc norm info
        if (state->rownorminfos) free(state->rownorminfos);
        state->rownorminfos = calloc(n_features + 1, sizeof(row_statistics_info));
        state->nconf = (norm_info){
            (str){"zscore", strlen("zscore")},
            1,
            state->rownorminfos,
            n_features
        };
        Dataset_norm_Zscore(&state->ds, state->nconf);
        Dataset_target_norm_Zscore(&state->ds, state->nconf);
        state->train_status = TS_IDLE;
    }
    ly += 50;

    // training config display
    const int max_iter = 400;
    const int n_alpha = 6;
    const int n_lambda = 30;
    const int n_repeats = 3;
    const double lambda_ratio = 0.001;

    sprintf(buf, "max_iter:  %d", max_iter);
    draw_label(buf, lx, ly, BLACK, f); ly += 22;
    sprintf(buf, "alphas:    0.1 0.2 0.4 0.6 0.8 1.0");
    draw_label(buf, lx, ly, BLACK, f); ly += 22;
    sprintf(buf, "lambdas:   %d/alpha (lambda_max path)", n_lambda);
    draw_label(buf, lx, ly, BLACK, f); ly += 22;
    sprintf(buf, "repeats:   %d (on subset)", n_repeats);
    draw_label(buf, lx, ly, BLACK, f); ly += 40;

    // train button
    Rectangle train_btn = {lx, ly, 200, 40};
    Color btn_col = (state->train_status == TS_DONE) ? (Color){100, 180, 100, 255} : (Color){60, 180, 60, 255};
    Color btn_hov = (state->train_status == TS_DONE) ? (Color){120, 200, 120, 255} : (Color){80, 210, 80, 255};
    draw_button((state->train_status == TS_DONE) ? "Retrain Model" : "Start Training",
                train_btn, btn_col, btn_hov, RAYWHITE, f);

    if (button_clicked(train_btn)) {
        // ---- training logic ----
        if (state->ds.data.shape.lines == 0) {
            // auto-load if not loaded
            size_t lines = getfilelines(state->data_filename);
            Dataset_init(&state->ds, (Mshape){lines - 1, n_features}, TASK_REGRESSION, (LabelTable){0});
            readcsv_mineraldataset(state->data_filename, &state->ds);
            state->actual_lines = state->ds.data.shape.lines;

            if (state->rownorminfos) free(state->rownorminfos);
            state->rownorminfos = calloc(n_features + 1, sizeof(row_statistics_info));
            state->nconf = (norm_info){
                (str){"zscore", strlen("zscore")},
                1,
                state->rownorminfos,
                n_features
            };
        }

        // ensure normalized
        Dataset_norm_Zscore(&state->ds, state->nconf);
        Dataset_target_norm_Zscore(&state->ds, state->nconf);

        // use subset for search
        const size_t subset_size = 300;
        const size_t search_n = (subset_size < state->actual_lines)
                                    ? subset_size : state->actual_lines;

        Dataset search_ds;
        Dataset_init(&search_ds, (Mshape){search_n, n_features}, TASK_REGRESSION, (LabelTable){0});
        memcpy(search_ds.data.data, state->ds.data.data, search_n * n_features * sizeof(double));
        memcpy(search_ds.target.y_reg, state->ds.target.y_reg, search_n * sizeof(double));

        size_t k_size = n_features + 1;
        if (state->model.para.k) free(state->model.para.k);
        state->model.para.k = calloc(k_size, sizeof(double));
        state->model.para.degree = n_features;

        int rseed = (int)time(NULL);
        double best_mse = DBL_MAX;
        double best_alpha = 0.0, best_lambda = 0.0;

        // track loss for the best combo
        if (state->loss_history) free(state->loss_history);
        state->loss_history = calloc(max_iter + 1, sizeof(double));
        state->loss_capacity = max_iter + 1;
        state->loss_count = 0;

        const double alpha_vals[6] = {0.1, 0.2, 0.4, 0.6, 0.8, 1.0};

        for (int ai = 0; ai < n_alpha; ai++) {
            double alpha = alpha_vals[ai];
            double lmax = compute_lambda_max(search_ds, alpha);
            double lambdas[30];
            generate_lambda_sequence(lambdas, n_lambda, lmax, lambda_ratio);

            for (int li = 0; li < n_lambda; li++) {
                double lambda = lambdas[li];
                double mse_sum = 0.0;

                for (int rp = 0; rp < n_repeats; rp++) {
                    memset(state->model.para.k, 0, k_size * sizeof(double));
                    Dataset ds_tr = {0}, ds_te = {0};
                    Dataset_split(search_ds, &ds_tr, &ds_te, 0.2, rseed + rp);

                    for (int it = 0; it < max_iter; it++) {
                        elasticNet_corrod_drop_iter(&state->model, ds_tr, lambda, alpha);

                        // record loss at intervals for the last repeat of the current combo
                        if (rp == n_repeats - 1 && li == 0 && ai == 0 && it % 20 == 0) {
                            double out[ds_tr.data.shape.lines];
                            pred_nd_linear_batch_vMatrix_arr(state->model, ds_tr.data, out);
                            double tmp = calc_mse_carr(ds_tr.target.y_reg, out, ds_tr.data.shape.lines);
                            if (state->loss_count < state->loss_capacity) {
                                state->loss_history[state->loss_count++] = tmp;
                            }
                        }
                    }

                    double out[ds_te.data.shape.lines];
                    pred_nd_linear_batch_vMatrix_arr(state->model, ds_te.data, out);
                    mse_sum += calc_mse_carr(ds_te.target.y_reg, out, ds_te.data.shape.lines);
                    Dataset_free(&ds_tr);
                    Dataset_free(&ds_te);
                }

                double ave_mse = mse_sum / n_repeats;
                if (ave_mse < best_mse) {
                    best_mse = ave_mse;
                    best_alpha = alpha;
                    best_lambda = lambda;
                }
            }
        }

        Dataset_free(&search_ds);

        // retrain on full dataset with best params
        memset(state->model.para.k, 0, k_size * sizeof(double));
        state->loss_count = 0;
        for (int it = 0; it < max_iter; it++) {
            elasticNet_corrod_drop_iter(&state->model, state->ds, best_lambda, best_alpha);
            if (it % 10 == 0 && state->loss_count < state->loss_capacity) {
                double out[state->ds.data.shape.lines];
                pred_nd_linear_batch_vMatrix_arr(state->model, state->ds.data, out);
                double tmp = calc_mse_carr(state->ds.target.y_reg, out, state->ds.data.shape.lines);
                state->loss_history[state->loss_count++] = tmp;
            }
        }

        state->best_alpha = best_alpha;
        state->best_lambda = best_lambda;
        state->best_mse = best_mse;
        state->train_status = TS_DONE;
    }
    ly += 55;

    // show best result
    if (state->train_status == TS_DONE) {
        sprintf(buf, "Best alpha = %.4f", state->best_alpha);
        draw_label(buf, lx, ly, BLACK, f); ly += 22;
        sprintf(buf, "Best lambda = %.8f", state->best_lambda);
        draw_label(buf, lx, ly, BLACK, f); ly += 22;
        sprintf(buf, "MSE    = %.6f (search subset)", state->best_mse);
        draw_label(buf, lx, ly, DARKGRAY, f); ly += 22;

        // evaluate on full data
        double output[state->ds.data.shape.lines];
        pred_nd_linear_batch_vMatrix_arr(state->model, state->ds.data, output);
        double full_mse = calc_mse_carr(state->ds.target.y_reg, output, state->ds.data.shape.lines);
        double full_r2  = calc_r2_carr(state->ds.target.y_reg, output, state->ds.data.shape.lines);
        sprintf(buf, "Full MSE = %.6f", full_mse);
        draw_label(buf, lx, ly, GREEN, f); ly += 22;
        sprintf(buf, "Full R^2  = %.4f", full_r2);
        draw_label(buf, lx, ly, GREEN, f); ly += 22;

        // original scale
        size_t target_row = n_features;
        double ave_t = state->nconf._info[target_row].ave;
        double std_t = state->nconf._info[target_row].stdvar;
        if (std_t > 1e-12) {
            double mse_orig = full_mse * std_t * std_t;
            sprintf(buf, "Orig RMSE = %.4f", sqrt(mse_orig));
            draw_label(buf, lx, ly, DARKGRAY, f); ly += 22;
        }
    }

    // right side: loss curve
    int rx = panel_x + panel_w / 2 + 20;
    int ry = panel_y + 30;
    int rw = panel_w / 2 - 50;
    int rh = panel_h - 60;

    draw_label_sz("Training Loss (MSE)", rx, ry, 18, BLACK, f);
    ry += 30;

    if (state->loss_count > 0) {
        // find min/max for scaling
        double loss_min = state->loss_history[0], loss_max = state->loss_history[0];
        for (size_t i = 0; i < state->loss_count; i++) {
            if (state->loss_history[i] < loss_min) loss_min = state->loss_history[i];
            if (state->loss_history[i] > loss_max) loss_max = state->loss_history[i];
        }
        double loss_range = loss_max - loss_min;
        if (loss_range < 1e-12) loss_range = 1.0;

        // draw axes
        DrawLine(rx, ry + rh, rx + rw, ry + rh, BLACK);
        DrawLine(rx, ry, rx, ry + rh, BLACK);

        // draw loss curve
        for (size_t i = 1; i < state->loss_count; i++) {
            float x1 = rx + (float)(i - 1) / (float)(state->loss_count - 1) * rw;
            float y1 = ry + rh - (float)((state->loss_history[i - 1] - loss_min) / loss_range) * rh;
            float x2 = rx + (float)i / (float)(state->loss_count - 1) * rw;
            float y2 = ry + rh - (float)((state->loss_history[i] - loss_min) / loss_range) * rh;
            DrawLineEx((Vector2){x1, y1}, (Vector2){x2, y2}, 2, BLUE);
        }

        // labels
        char valbuf[16];
        sprintf(valbuf, "%.4f", loss_max);
        draw_label_sz(valbuf, rx + 4, ry - 2, 12, DARKGRAY, f);
        sprintf(valbuf, "%.4f", loss_min);
        draw_label_sz(valbuf, rx + 4, ry + rh - 16, 12, DARKGRAY, f);
        sprintf(valbuf, "%zu", state->loss_count);
        draw_label_sz(valbuf, rx + rw - 20, ry + rh + 4, 12, DARKGRAY, f);
        draw_label_sz("iter", rx + (double)rw / 2 - 10, ry + rh + 4, 12, DARKGRAY, f);
    } else {
        draw_label("(run training to see loss curve)", rx, ry, GRAY, f);
    }
}

/* ===== Scene: Predict ===== */

void draw_text_input_box(Rectangle bounds, int focused, Font f) {
    Color c = focused ? (Color){200, 220, 255, 255} : (Color){240, 240, 245, 255};
    DrawRectangleRec(bounds, c);
    DrawRectangleLinesEx(bounds, focused ? 2 : 1,
                         focused ? BLUE : (Color){180, 180, 190, 255});
}

void scene_predict_draw(AppState* state) {
    Font f = state->font;

    if (!(state->train_status == TS_DONE)) {
        draw_label_sz("Model not trained yet. Go to Train tab first.",
                      20, tabbar_height + 40, 20, GRAY, f);
        return;
    }

    int px = 40;
    int py = tabbar_height + 30;
    int pw = winsize.x - 80;

    draw_label_sz("Make a Prediction", px, py, 24, BLACK, f);
    py += 40;

    // feature names
    const char* fnames[11] = {
        "allelectrons_Total", "density_Total", "allelectrons_Average",
        "val_e_Average", "atomicweight_Average", "ionenergy_Average",
        "el_neg_chi_Average", "R_vdw_element_Average", "R_cov_element_Average",
        "zaratio_Average", "density_Average"
    };

    // draw input grid
    int cols = 3;
    float cell_w = 280;
    float cell_h = 56;
    float start_x = px;
    float start_y = py;

    for (int i = 0; i < n_features; i++) {
        int col = i % cols;
        int row = i / cols;
        float cx = start_x + col * (cell_w + 20);
        float cy = start_y + row * (cell_h + 10);

        draw_label(fnames[i], cx, cy, DARKGRAY, f);

        Rectangle ibox = {cx, cy + 18, cell_w - 40, 28};
        draw_text_input_box(ibox, i == state->pred_focus, f);

        char valbuf[32];
        sprintf(valbuf, "%.2f", state->pred_input[i]);
        draw_label(valbuf, ibox.x + 6, ibox.y + 4, BLACK, f);

        // click to focus
        if (button_clicked(ibox)) {
            state->pred_focus = i;
        }

        // keyboard input for focused box
        if (i == state->pred_focus) {
            int key = GetCharPressed();
            while (key > 0) {
                if (key >= '0' && key <= '9' || key == '.' || key == '-') {
                    // simple: just set the numeric value by reading key
                }
                key = GetCharPressed();
            }
            if (IsKeyPressed(KEY_TAB)) {
                state->pred_focus = (state->pred_focus + 1) % n_features;
            }
        }
    }

    // predict button
    int btn_row = (n_features + cols - 1) / cols;
    Rectangle pred_btn = {start_x, start_y + btn_row * (cell_h + 10) + 20, 200, 40};
    draw_button("Predict Hardness", pred_btn,
                (Color){60, 100, 200, 255}, (Color){80, 130, 230, 255}, RAYWHITE, f);

    if (button_clicked(pred_btn)) {
        // normalize and predict
        double normed[11];
        for (int i = 0; i < n_features; i++) {
            double a = state->nconf._info[i].ave;
            double s = state->nconf._info[i].stdvar;
            normed[i] = (s > 1e-12) ? (state->pred_input[i] - a) / s : 0.0;
        }
        double pred_norm = pred_nd_linear_arr(state->model, normed, n_features);
        state->pred_result = denorm_prediction_Zscore(pred_norm, state->nconf, n_features);
        state->pred_done = 1;
    }

    // show result
    if (state->pred_done) {
        int rwx = start_x;
        int rwy = start_y + btn_row * (cell_h + 10) + 80;
        draw_label_sz("Prediction Result:", rwx, rwy, 20, DARKGRAY, f);
        char resbuf[64];
        sprintf(resbuf, "Mohs Hardness = %.4f", state->pred_result);
        draw_label_sz(resbuf, rwx, rwy + 30, 28, BLUE, f);
    }

    // hint
    draw_label_sz("Click a value box, then press Tab to move between fields",
                  start_x, winsize.y - 40, 14, LIGHTGRAY, f);
}

/* ===== Scene: About ===== */

void scene_about_draw(AppState* state) {
    Font f = state->font;
    int cx = winsize.x / 2;

    const char* title = "About This Project";
    Vector2 ts = MeasureTextEx(f, title, 30, 1.0);
    DrawTextEx(f, title,
        (Vector2){(winsize.x - ts.x) / 2, 150}, 30, 1.0, BLACK);

    const char* lines[] = {
        "Elastic Net Regression for Mohs Hardness Prediction",
        "",
        "Author: skl, u202540270",
        "Course: USTB Minor Term — Machine Learning Utilities",
        "",
        "This application demonstrates elastic net regression",
        "using coordinate descent with lambda_max path search.",
        "It uses raylib for visualization and the xxq_mlutils",
        "library for data handling and model training.",
        "",
        "Dataset: Mineral Dataset Supplementary Info (~620 samples)",
        "Features: 11 elemental and physical properties",
        "Target: Mohs Hardness",
        "",
        "Techniques: Z-score normalization, lambda_max path",
        "hyperparameter search, denormalization for interpretable output.",
        "",
        "Template text — replace with real info.",
        ""
    };

    int nlines = sizeof(lines) / sizeof(lines[0]);
    int ly = 200;
    for (int i = 0; i < nlines; i++) {
        draw_label_sz(lines[i], cx - 300, ly, 16,
                      (i == 0 || i == 2) ? BLACK : DARKGRAY, f);
        ly += 22;
    }
}

/* ===== Application State Setup ===== */

void app_init(AppState* state) {
    memset(state, 0, sizeof(AppState));
    strncpy(state->data_filename, "ourproj/data/Mineral_Dataset_Supplementary_Info.csv", sizeof(state->data_filename) - 1);
    state->plot_col_x = 0;
    state->plot_col_y = 1;

    // init prediction inputs with some reasonable defaults
    state->pred_input[0] = 200.0;
    state->pred_input[1] = 25.0;
    state->pred_input[2] = 15.0;
    state->pred_input[3] = 4.0;
    state->pred_input[4] = 30.0;
    state->pred_input[5] = 10.0;
    state->pred_input[6] = 2.5;
    state->pred_input[7] = 1.8;
    state->pred_input[8] = 1.0;
    state->pred_input[9] = 0.5;
    state->pred_input[10] = 5.0;

    // try to load Cascadia Code font
    if (FileExists("res/fonts/ttf/CascadiaCode.ttf")) {
        state->font = LoadFontEx("res/fonts/ttf/CascadiaCode.ttf", 64, 0, 250);
    } else {
        state->font = GetFontDefault();
    }
}

void app_cleanup(AppState* state) {
    if (state->ds.data.data) Dataset_free(&state->ds);
    if (state->model.para.k) free(state->model.para.k);
    if (state->rownorminfos) free(state->rownorminfos);
    if (state->loss_history) free(state->loss_history);
}

/* ===== Main ===== */

int main() {
    srand((unsigned int)time(NULL));

    InitWindow(winsize.x, winsize.y, "Elastic Net — Mohs Hardness Predictor");
    SetTargetFPS(30);

    AppState state;
    app_init(&state);

    SceneId current_scene = SCENE_COVER;

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);

        draw_nav_bar(&current_scene, state.font);

        switch (current_scene) {
            case SCENE_COVER:
                scene_cover_draw(&state);
                break;
            case SCENE_DATA:
                scene_data_draw(&state);
                break;
            case SCENE_TRAIN:
                scene_train_draw(&state);
                break;
            case SCENE_PREDICT:
                scene_predict_draw(&state);
                break;
            case SCENE_ABOUT:
                scene_about_draw(&state);
                break;
            default:
                break;
        }

        EndDrawing();
    }

    app_cleanup(&state);
    CloseWindow();
    return 0;
}