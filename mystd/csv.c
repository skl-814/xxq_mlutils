#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <vadefs.h>
#include <stdbool.h>
#include <string.h>

// p: ptr to a char array
char* csv_nextchr(const char* *p) {
    const char* s = *p;
    static char tokens[4096];
    tokens[0] = '\0'; // for return a empty string if nothing read
    const size_t token_size = 4096;
    const size_t token_len = token_size - 1;

    if (*s==0) { // at thr end
        return NULL;
    }
    bool in_quote = false;
    size_t i=0;

    while(*s!=0) {
        if (!in_quote) {
            if (*s == ',') { // split for csv line
                break;
                
            } else if (*s=='"') { // go to a quoted area
                in_quote = true;
                
            } else {
                if (i<token_len) { // normal char
                    tokens[i++] = *s;
                }
            }
            s++;

        } else {
            if (*s=='"') { // use " and "" as escaped " in csv quoted area
                if (*(s+1)=='"') { // "xxxx""
                    if (i<token_len) {
                        tokens[i++] = '"'; // a " in a quoted area
                        s++; // skip the first " of ""
                    } 
                } else {
                    in_quote = false; // go out of quoted area
                }
            } else { // common char
                if (i<token_len) {
                    tokens[i++] = *s;
                }
            }
            s++;
        }
    }
    return tokens;
}



// int csv_scan(const char* line, const char* fmt, ...) {
//     va_list vp;
//     va_start(vp,fmt);
   
//     char* token = line;
    
//     while (*fmt) {
//         if (*fmt=='%' && *(fmt+1)!=0) {
//             switch (*fmt) {
//                 case 'd': {
//                     int* d = va_arg(vp, int*);
//                     token = csv_nextchr(&line);
//                     if (token) {
//                         *d  = atoi(token);
//                     }
//                 }
//             }
//         }
//     }


//     va_end(vp);
// }