//
// Created by amapekibert on 9/26/25.
//

/*
#include <stdio.h>     // printf
#include <stdlib.h>    // free
#include <zstd.h>      // presumes zstd library is installed
#include "common.h"

int decompressZstd() {





    // Helper functions, CHECK(), and CHECK_ZSTD()

static void decompress(const char* fname)
    {
        size_t cSize;
        void* const cBuff = mallocAndLoadFile_orDie(fname, &cSize);

        unsigned long long const rSize = ZSTD_getFrameContentSize(cBuff, cSize);
        CHECK(rSize != ZSTD_CONTENTSIZE_ERROR, "%s: not compressed by zstd!", fname);
        CHECK(rSize != ZSTD_CONTENTSIZE_UNKNOWN, "%s: original size unknown!", fname);

        void* const rBuff = malloc_orDie((size_t)rSize);

        size_t const dSize = ZSTD_decompress(rBuff, rSize, cBuff, cSize);
        CHECK_ZSTD(dSize);
        CHECK(dSize == rSize, "Impossible because zstd will check this condition!");

        printf("%25s : %6u -> %7u \n", fname, (unsigned)cSize, (unsigned)rSize);

        free(rBuff);
        free(cBuff);
    }

    int main(int argc, const char** argv)
    {
        const char* const exeName = argv[0];

        if (argc!=2) {
            printf("wrong arguments\n");
            printf("usage:\n");
            printf("%s FILE\n", exeName);
            return 1;
        }

        decompress(argv[1]);

        printf("%s correctly decoded (in memory). \n", argv[1]);

        return 0;
    }

}

int decompressTar() {

}

*/