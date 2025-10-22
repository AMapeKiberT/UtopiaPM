// //
// // Created by nam on 21.10.2025.
// //
//
// #include "init_dirs.h"
//
// #include <libintl.h>
// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <unistd.h>
// #include <sys/stat.h>
// #include <sys/types.h>
// #include <linux/limits.h>
//
// // If error returns null pointer.
// char * whoami() {
//     char buf[32];
//     FILE * fp = popen("whoami", "r");
//     if (fp == NULL) {
//         return nullptr;
//     }
//     fgets(buf, sizeof(buf), fp);
//     char* result = malloc(strlen(buf)+1); // !!! Memory leak if not freed later. !!!
//     strcpy(result, buf);
//     return result;
// }
//
// // Return codes     //
// // 0 - OK           //
// // 1 - actual error //
// // 2 - user is root //
//
// struct stat st = {0};
//
// bool check_for_existence(const char* path) {
//     if (stat(path, &st) == -1) {
//         return 0;
//     }
//     return 1;
// }
//
// // -1 = error
// int create_directory(const char* path) {
//     return mkdir(path, 0700);
// }
//
// int init_dirs() {
//     const char * username = whoami();
//     printf("Username: %s\n", username);
//     char * homeEnv = getenv("HOME");
//     printf("HomeEnv: %s\n", homeEnv);
//     if (homeEnv == NULL || username == NULL) {
//         return 1;
//     }
//     if (strcmp(username, "root") == 0) {
//         return 2;
//     }
//     char path1[PATH_MAX];
//     char path2[PATH_MAX];
//
//     snprintf(path1, sizeof(path1), "%s/.bin/asd/s", homeEnv);
//     snprintf(path2, sizeof(path2), "%s/.cache", homeEnv);
//
//     if (!check_for_existence(path1)) {
//         if (create_directory(path1) == -1) {
//             printf(_("Couldn't create folder.\n"));
//         }
//     }
//     if (!check_for_existence(path2)) {
//         if (create_directory(path1) == -1) {
//             printf(_("Couldn't create folder.\n"));
//         }
//     }
//     free((char*)username);
//     return 0;
// }