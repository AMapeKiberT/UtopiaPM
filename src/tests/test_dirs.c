// //
// // Created by nam on 21.10.2025.
// //
//
// #include <stdio.h>
// #include <stdlib.h>
// #include <linux/limits.h>
//
// #include "../init_dirs.h"
//
// int main() {
//     const int result = init_dirs();
//     char * homeEnv = getenv("HOME");
//     if (result == 2) {
//         printf("OK. Running as root. Intended behavior. Error code: %d\n", result);
//         return 0;
//     }
//     if (result != 0) {
//         printf("Error: one of functions has failed in init_dirs\n");
//         printf("Error code: %d\n", result);
//         return result;
//     }
//     char fname[PATH_MAX];
//     char fname2[PATH_MAX];
//
//     snprintf(fname, sizeof(fname), "%s/.bin", homeEnv);
//     snprintf(fname2, sizeof(fname2), "%s/.cache", homeEnv);
//     if (check_for_existence(fname)) {
//         printf("OK. ~/.bin exists.\n");
//     } else {
//         printf("Error: ~/.bin does not exist. Function failure.\n");
//         return 1;
//     }
//     if (check_for_existence(fname2)) {
//         printf("OK. ~/.cache exists.\n");
//     } else {
//         printf("Error: ~/.cache does not exist.\n");
//     }
// }