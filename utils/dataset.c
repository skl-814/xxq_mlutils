#include "dataset.h"
#include "matrix.h"
#include "smath.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h> // operate on Label,str

double maxlf(double a,double b) {
    return ( a>b ? a : b );
}

double minlf(double a,double b) {
    return ( a<b ? a : b );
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

// decode iLabel(index (int) of Label (str)) to Label name
// return "Unknown" if not found
str Label_decode(const int ilab, const LabelTable labtable) {
    char failed_label[] = "Unknown";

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
        ds->target.y_reg = (double*) calloc(shape.rows, sizeof(double));
    } else if (task==TASK_CLASSIFICATION) {
        ds->target.y_class = (int*) calloc(shape.rows, sizeof(int));
    } else if (task == TASK_UNLABELED) {
        ; // pass,do nothing
    } else {
        printf("Debug: this task type haven't have implement yet!\n");
    }

    ds->labtable = labtable;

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

// return how many Vec2 were assigned with value ( refered from vMatrix_to_LVector2() )
size_t Dataset_to_vLVector2(const Dataset ds, LVector2 lvec) {
    return vMatrix_to_LVector2(ds.data, lvec);
}