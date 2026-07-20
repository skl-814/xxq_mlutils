#include "dataset.h"
#include "matrix.h"
#include "random.h"
#include "smath.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h> // operate on Label,str

double maxlf(double a, double b) {
    return ( a > b ? a : b );
}

double minlf(double a, double b) {
    return ( a < b ? a : b );
}

/*
malloc mem if labtable.indexs or labtable.Labels is NULL
if labtable.Labels==NULL, will malloc suitable mem for it,
note: this func doens't deep copy every Label (str) into labtable, so don't free them before you want to free the labtable.

return ptr of the labtable, or NULL if failed (mostly because failed mem alloc)
*/
LabelTable* LabelTable_init(LabelTable* labtable, const int* indexs, const str* label_names, const size_t count) {
    
    if (labtable->Labels!=NULL&&labtable->indexs!=NULL) {
        ; // pass
        // for (size_t i=0;i<count;i++) {
        //     labtable->indexs[i] = indexs[i];
        //     strcpy_s(labtable.Labels[i].string, labtable.Labels->len, label_names[i].string);
        // }

    } else if (labtable->Labels!=NULL&&labtable->indexs==NULL) {
        int* ptr = (int*) calloc(count, sizeof(int));
        labtable->indexs = ptr;
        if (ptr==NULL) {
            return NULL;
        }

        // for (size_t i=0;i<count;i++) {
        //     labtable->indexs[i] = indexs[i];
        //     strcpy_s(labtable->Labels[i].string, labtable.Labels->len, label_names[i].string);
        // }
        
    } else if (labtable->Labels==NULL&&labtable->indexs!=NULL) {
        str* ptr = (str*) calloc(count, sizeof(str));
        labtable->Labels = ptr;
        if (ptr==NULL) {
            return NULL;
        }

        // for (size_t i=0;i<count;i++) {
        //     labtable->indexs[i] = indexs[i];
        //     labtable->Labels[i] = label_names[i];
        // }
    } else { // labtable.Labels==NULL&&labtable.indexs==NULL
        int* iptr = (int*) calloc(count, sizeof(int));
        str* sptr = (str*) calloc(count, sizeof(str));
        labtable->indexs = iptr;
        labtable->Labels = sptr;
        if (iptr==NULL||sptr==NULL) {
            return NULL;
        }

        // for (size_t i=0;i<count;i++) {
        //     labtable->indexs[i] = indexs[i];
        //     labtable->Labels[i] = label_names[i];
        // }
    }
    for (size_t i=0;i<count;i++) {
        labtable->indexs[i] = indexs[i];
        labtable->Labels[i] = label_names[i];
    }
    labtable->len = count;
    return labtable;
}

// free the labtable itself. does't free the memory of refered source label_names (str)
void LabelTable_free(LabelTable* labtable) {
    free(labtable->Labels);
    free(labtable->indexs);
}

// free the labtable itself. also free the memory of refered source label_names (str)
void LabelTable_free2(LabelTable* labtable) {
    // free the (str) labtable->Label[i].string
    for (size_t i=0;i<labtable->len;i++) {
        free(labtable->Labels[i].string);
        labtable->Labels[i].len = 0;
    }
    free(labtable->Labels);
    free(labtable->indexs);
}

void LabelTable_copy(const LabelTable src, LabelTable* dst) {
    dst->len = src.len;
    memcpy(dst->indexs,src.indexs, src.len* sizeof(int));
    memcpy(dst->Labels, src.Labels, src.len* sizeof(str));
}

// decode iLabel(index (int) of Label (str)) to Label name
// return "Unknown" if not found
str Label_decode(const int ilab, const LabelTable labtable) {
    static char failed_label[] = "Unknown";

    if (labtable.len==0) {
        printf("Debug: get empty labtable\n");
        return (str) {
            failed_label,
            strlen(failed_label)
        };
    }

    for (size_t i=0;i<labtable.len;i++) {
        if (ilab==labtable.indexs[i]) {
            return labtable.Labels[i];
        }
    }
    return (str) {
        failed_label,
        strlen(failed_label)
    };
}

// encode Label name (str) to iLabel(index (int) of Label (str)) 
// return -1 if not found
int Label_encode(const str label, const LabelTable labtable) {
    if (labtable.len==0) {
        printf("Debug: get empty labtable\n");
        return -1;
    }
    for (size_t i=0;i<labtable.len;i++) {
        if (strcmp(label.string, labtable.Labels[i].string)==0) {
            return labtable.indexs[i];
        }
    }
    printf("\tDebug: unknown label: %s\n", label.string);
    return -1;
}

// encode Label name (char[]) to iLabel(index (int) of Label (str))
// it's only for better performance in some situation
// return -1 if not found
int Label_encode_str(const char* label, const LabelTable labtable) {
    if (labtable.len==0) {
        printf("Debug: get empty labtable\n");
        return -1;
    }
    for (size_t i=0;i<labtable.len;i++) {
        if (strcmp(label, labtable.Labels[i].string)==0) {
            return labtable.indexs[i];
        }
    }
    return -1;
}

// note: theoritically, you can adjust the data by directly operate on ds.data (vMatrix), but is't not recommended
Dataset* Dataset_init(Dataset* ds, const Mshape shape, const TaskType task, const LabelTable labtable) {
    if (ds==NULL) {
        printf("Debug: failed while init dataset as given *ds is NULL\n");
        return NULL;

    }
    vMatrix_init(&ds->data, shape);
    if (ds->data.data==NULL) {
        printf("Debug: failed at vMatrix_init() while init dataset\n");
        return NULL;
    }

    ds->task = task;

    if (task==TASK_REGRESSION) {
        ds->target.y_reg = (double*) calloc(shape.lines, sizeof(double));
    } else if (task==TASK_CLASSIFICATION) {
        ds->target.y_class = (int*) calloc(shape.lines, sizeof(int));
    } else if (task == TASK_UNLABELED) {
        ; // pass,do nothing
    } else {
        printf("Warning: this task type haven't have implement yet!\n");
    }

    ds->labtable = labtable;
    ds->normized = false;

    return ds;
}
// it will destory the vMatrix that used to store data, but won't free the labtable
void Dataset_free(Dataset* ds) {
    vMatrix_free(&ds->data);
    if (ds->task==TASK_REGRESSION) {
        free(ds->target.y_reg);
    } else if (ds->task==TASK_CLASSIFICATION) {
        free(ds->target.y_class);
    } else if (ds->task==TASK_UNLABELED) {
        ; // pass
    } else {
        printf("Debug: this task type haven't have implement yet!\n");
        return;
    }

}

// labtable is shared,don't free it twice!
// use Dataset_copy2() for copy labtable  
void Dataset_copy(const Dataset src, Dataset* dst) {
    vMatrix_copy(src.data, &dst->data);
    dst->task = src.task;
    if (src.task==TASK_REGRESSION) {
        memcpy(dst->target.y_reg, src.target.y_reg, src.data.shape.lines* sizeof(double));
    } else if(src.task==TASK_CLASSIFICATION) {
        memcpy(dst->target.y_class, src.target.y_class, src.data.shape.lines* sizeof(int));
    } else if (src.task==TASK_UNLABELED) {
        ; // pass
    } else {
        printf("Warning: this task type haven't have implement yet!\n");
    }
    dst->labtable = src.labtable;
    dst->normized = src.normized;
}

// labtable is copied too
// use Dataset_copy() for not copy labtable  
void Dataset_copy2(const Dataset src, Dataset* dst) {
    vMatrix_copy(src.data, &dst->data);
    dst->task = src.task;
    if (src.task==TASK_REGRESSION) {
        memcpy(dst->target.y_reg, src.target.y_reg, src.data.shape.lines* sizeof(double));
    } else if(src.task==TASK_CLASSIFICATION) {
        memcpy(dst->target.y_class, src.target.y_class, src.data.shape.lines* sizeof(int));
    } else if (src.task==TASK_UNLABELED) {
        ; // pass
    } else {
        printf("Warning: this task type haven't have implement yet!\n");
    }
    LabelTable_copy(src.labtable, &dst->labtable);
    dst->normized = src.normized;
}


// return how many Vec2 were assigned with value ( refered from vMatrix_to_LVector2() )
size_t Dataset_to_vLVector2(const Dataset ds, LVector2 lvec) {
    return vMatrix_to_LVector2(ds.data, lvec);
}

// Z score normalize for Dataset

/*
normalzie the (Dataset) ds using Z-score
return 0 for succeeded,
1 for mismatch of ds.data.shape.rows and nconf._info_count,
2 for wrong normalize type 
*/
int Dataset_norm_Zscore(Dataset* ds, norm_info nconf) {
    if (nconf._info_count != ds->data.shape.rows) {
        return 1;
    }
    if (nconf.norm_type_id == 1) {
        vMatrix* m = &ds->data;
        for (size_t j=0;j<m->shape.rows;j++) {
            // each row
            double ave = vMatrix_ave_row(*m, j);
            double stdvar  = vMatrix_std_deviation_row(*m, j);
            double var = vMatrix_variance_row(*m, j);
            
            // store info if need denormalize
            nconf._info[j].ave = ave;
            nconf._info[j].stdvar = stdvar;
            nconf._info[j].var = var;

            // set all the row to 0 if stdvar is 0
            if (stdvar<1e-12) {
                for (size_t i=0;i<m->shape.lines;i++) {
                    m->data[m->shape.rows*i + j] = 0;
                }
                continue;
            }

            for (size_t i=0;i<m->shape.lines;i++) {
                m->data[m->shape.rows*i + j] = (m->data[m->shape.rows*i + j] - ave) / stdvar;
            }
        }
        ds->normized = true;
        return 0;

    } else {
        printf("Debug: wrong normalize type: nconf.norm_type_id=%d, \n", nconf.norm_type_id);
        return 2;
    }

}


/*
normalzie the (Dataset) ds using Z-score with existing Zscore para form train dataset
return 0 for succeeded,
1 for mismatch of ds.data.shape.rows and nconf._info_count,
2 for wrong normalize type 
*/
int predDataset_norm_Zscore(Dataset* ds, const norm_info nconf) {
    if (nconf._info_count != ds->data.shape.rows) {
        return 1;
    }
    if (nconf.norm_type_id == 1) {
        vMatrix* m = &ds->data;
        for (size_t j=0;j<m->shape.rows;j++) {
            // each row
            double ave = nconf._info[j].ave;
            double stdvar  = nconf._info[j].stdvar;
            double var = nconf._info[j].var;
        

            // set all the row to 0 if stdvar is 0
            if (stdvar<1e-12) {
                for (size_t i=0;i<m->shape.lines;i++) {
                    m->data[m->shape.rows*i + j] = 0;
                }
                continue;
            }

            for (size_t i=0;i<m->shape.lines;i++) {
                m->data[m->shape.rows*i + j] = (m->data[m->shape.rows*i + j] - ave) / stdvar;
            }
        }
        ds->normized = true;
        return 0;

    } else {
        printf("Debug: wrong normalize type: nconf.norm_type_id=%d, \n", nconf.norm_type_id);
        return 2;
    }
}

/*
if dim <= nconf._count, use dim as the dimension of inputs, else do nothing and return 1
normalzie only one line of data using Z-score with existing Zscore para form train dataset, must have corresponding 'rows'(dimension) to the dataset
return 0 for succeeded,
1 for mismatch of ds.data.shape.rows and nconf._info_count,
2 for wrong normalize type 
*/
int predDataset_norm_Zscore_one(const double* inputs, double* normalized_inputs, const size_t dim, const norm_info nconf) {
    size_t j = dim-1;
    if (nconf.norm_type_id==1) {

    
        if (nconf._info_count < dim) {
            return 1;
        } else if (nconf._info_count > dim) {
            ; // pass,count = dim
        } 
        for (size_t i=0;i<dim;i++) {
            double ave = nconf._info[i].ave;
            double stdvar  = nconf._info[i].stdvar;
            double var = nconf._info[i].var;

            // set to 0 if stdvar is 0
            if (stdvar<1e-12) {
                normalized_inputs[i] = 0;
                continue;
            }

            normalized_inputs[i] = (inputs[i] - ave) / stdvar;
        }
        
        return 0;

    } else {
        printf("Debug: wrong normalize type: nconf.norm_type_id=%d, \n", nconf.norm_type_id);
        return 2;
    }
}

/*
denormalzie the (Dataset) ds that was using Z-score
return 0 for succeeded,
1 for mismatch of ds.data.shape.rows and nconf._info_count,
2 for wrong normalize type 
*/
int Dataset_denorm_Zscore(Dataset* ds, norm_info nconf) {
    if (nconf._info_count != ds->data.shape.rows) {
        return 1;
    }
    if (nconf.norm_type_id == 1) {
        vMatrix* m = &ds->data;
        for (size_t j=0;j<m->shape.rows;j++) {
            // each row
            double ave = nconf._info[j].ave;
            double stdvar  = nconf._info[j].stdvar;

            // set all the row to 0 if stdvar is 0
            if (stdvar<1e-12) {
                ; // pass

                // for (size_t i=0;i<m->shape.lines;i++) {
                //     m->data[m->shape.rows*i + j] = 0;
                // }
                // return 0;
            }

            for (size_t i=0;i<m->shape.lines;i++) {
                m->data[m->shape.rows*i + j] = m->data[m->shape.rows*i + j] * stdvar + ave;
            }
        }
        ds->normized = false;
        return 0;

    } else {
        printf("Debug: wrong normalize type: nconf.norm_type_id=%d, \n", nconf.norm_type_id);
        return 2;
    }

}

double denorm_prediction_Zscore(double normed_val, norm_info nconf, const size_t row) {
    if (nconf.norm_type_id==1) {
        double ave = nconf._info[row].ave;
        double stdvar = nconf._info[row].stdvar;
        
        return normed_val * stdvar + ave;
    }
    return normed_val;
}

/*
normalzie the (Dataset) ds.target.y_reg using Z-score
return 0 for succeeded,
1 for mismatch of ds.data.shape.rows and nconf._info_count,
2 for wrong normalize type 
*/
int Dataset_target_norm_Zscore(Dataset* ds, norm_info nconf) {
    if (nconf._info_count != ds->data.shape.rows) {
        return 1;
    }
    if (nconf.norm_type_id == 1) {
        const size_t len = ds->data.shape.lines;

        // each row
        double ave = average_carr(ds->target.y_reg, len);
        double var = _variance_carr(ds->target.y_reg, len, ave);
        double stdvar  = sqrt(var); //std_deviation_carr(ds->target.y_reg, len);
            
        // store info if need denormalize
        size_t j = ds->data.shape.rows; // store the normalization info at the row
        nconf._info[j].ave = ave;
        nconf._info[j].stdvar = stdvar;
        nconf._info[j].var = var;

        // set all the row to 0 if stdvar is 0
        if (stdvar<1e-12) {
            for (size_t i=0;i<len;i++) {
                ds->target.y_reg[i] = 0;
            }
            return 0;
        }

        for (size_t i=0;i<len;i++) {
           ds->target.y_reg[i] = (ds->target.y_reg[i] - ave) / stdvar;
        }
        
        return 0;

    } else {
        printf("Debug: wrong normalize type: nconf.norm_type_id=%d, \n", nconf.norm_type_id);
        return 2;
    }

}

bool Dataset_is_metadata_eq(const Dataset dsa, const Dataset dsb) {
    if (
        Mshape_eq(dsa.data.shape, dsb.data.shape)&&
        dsa.task == dsb.task&&
        (dsa.labtable.indexs==dsb.labtable.indexs&&
            (
                dsa.labtable.Labels->len==dsb.labtable.Labels->len&&
                dsa.labtable.Labels->string==dsb.labtable.Labels->string
            )&&
            dsa.labtable.len==dsb.labtable.len
        )&&
        dsa.normized==dsb.normized
    ) {
        return true;
    }
    return false;
}
// please set ds_train={0}, ds_test={0} before use this
// split the given dataset to ds_train and ds_test
// return 0 if succeeded, -1 if failed to init the ds_train,ds_test
int Dataset_split(const Dataset ds, Dataset* ds_train, Dataset* ds_test, const double test_size, const int rseed) {
    srand(rseed);
    size_t test_len = ds.data.shape.lines * test_size;
    size_t train_len = ds.data.shape.lines - test_len;

    // detect the ds_train,ds_test, skip re-init if they have suitable matrix and metadata
    bool init_failed=false;
    if (ds_train->data.data!=NULL) { // has already init
        if (Mshape_eq(ds_train->data.shape, (Mshape) {train_len, ds.data.shape.rows})) {
            ; // pass
        } else {
            Dataset_free(ds_train);
            if (!Dataset_init(ds_train, (Mshape) {train_len, ds.data.shape.rows}, ds.task, ds.labtable)) {
                init_failed = true;
    
            }
        }
    } else { // hasn't init
        if (!Dataset_init(ds_train, (Mshape) {train_len, ds.data.shape.rows}, ds.task, ds.labtable)) {
            init_failed = true;
        }
    }
    if (ds_test->data.data!=NULL) { // has already init
        if (Mshape_eq(ds_test->data.shape, (Mshape) {test_len, ds.data.shape.rows})) {
            ; // pass
        } else {
            Dataset_free(ds_test);
            if (!Dataset_init(ds_test, (Mshape) {test_len, ds.data.shape.rows}, ds.task, ds.labtable)) {
                init_failed = true;
    
            }
        }
    } else { // hasn't init
        if (!Dataset_init(ds_test, (Mshape) {test_len, ds.data.shape.rows}, ds.task, ds.labtable)) {
            init_failed = true;
        }
    }
       
    if (init_failed) {
        printf("Debug: failed to init train and test dataset\n");
        return -1;
    }

    // store the assignment state of data
    bool ids[ds.data.shape.lines];
    for (size_t i=0;i<ds.data.shape.lines;i++) {
        ids[i] = 0;
    }
    // assign for the ds_train
    for (size_t i=0;i<train_len;i++) {
        // get random line
        size_t id;
        do {
            id = randsize_t(0, ds.data.shape.lines);
        } while (ids[id]);
        
        // assign value for each row
        for (size_t j=0;j<ds.data.shape.rows;j++) {
            ds_train->data.data[ds_train->data.shape.rows*i + j] = ds.data.data[ds.data.shape.rows*id + j];
        }
        ids[id] = true;

        // copy ds.target
        if (ds.task==TASK_CLASSIFICATION) {
            ds_train->target.y_class[i] = ds.target.y_class[id];
        } else if (ds.task==TASK_REGRESSION) {
            ds_train->target.y_reg[i] = ds.target.y_reg[id];
        } else if (ds.task==TASK_UNLABELED) {
            ; // pass
        } else {
            printf("Warning: this task type haven't have implement yet!\n");
        }
        
    }
    // assign for the ds_test
    for (size_t i=0;i<test_len;i++) {
        // get random line
        size_t id;
        do {
            id = randsize_t(0, ds.data.shape.lines);
        } while (ids[id]);

        // assign value for each row
        for (size_t j=0;j<ds.data.shape.rows;j++) {
            ds_test->data.data[ds_test->data.shape.rows*i + j] = ds.data.data[ds.data.shape.rows*id + j];
        }
        ids[id] = true;
        
        // copy ds.target
        if (ds.task==TASK_CLASSIFICATION) {
            ds_test->target.y_class[i] = ds.target.y_class[id];
        } else if (ds.task==TASK_REGRESSION) {
            ds_test->target.y_reg[i] = ds.target.y_reg[id];
        } else if (ds.task==TASK_UNLABELED) {
            ; // pass
        } else {
            printf("Warning: this task type haven't have implement yet!\n");
        }
    }
    return 0;
}

/*
merge two dataset into one.the source will be freed
the rows of ads,bds should be the same
the tasktype of dsa,dsb should be the same
the labeltable will use the ads.labtable
*/ 
int Dataset_merge(Dataset* ads, Dataset* bds ,Dataset* rt) {
    if (ads->data.shape.rows==bds->data.shape.rows) {
        Dataset_init(rt, (Mshape) {ads->data.shape.lines+bds->data.shape.lines}, ads->task, ads->labtable);
        if (rt->data.data==NULL) {
            return -1;
        }

        // copy matrix
        vMatrix_copy(ads->data, &rt->data);
        size_t ads_size = ads->data.shape.lines * ads->data.shape.rows;
        vMatrix_copy(bds->data, &rt->data+ads_size);

        // copy target
        if (ads->task==bds->task) {
            if (ads->task==TASK_REGRESSION) {
                memcpy(rt->target.y_reg, ads->target.y_reg, ads->data.shape.lines* sizeof(double));
                memcpy(rt->target.y_reg+ads->data.shape.lines, bds->target.y_reg, bds->data.shape.lines* sizeof(double));

            } else if (ads->task==TASK_CLASSIFICATION) {
                memcpy(rt->target.y_class, ads->target.y_class, ads->data.shape.lines* sizeof(double));
                memcpy(rt->target.y_class+ads->data.shape.lines, bds->target.y_class, bds->data.shape.lines* sizeof(double));

            }
        }
                
        // share labtable

        rt->labtable = ads->labtable;
        return 0;
    }
    return 1;
} 
