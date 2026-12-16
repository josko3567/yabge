/**
 >> INSCRIBING: >-----------------------------------------<
 *
 *  > PROJECT: yabge
 *
 *  > AUTHOR:
 *      > NAME: Joško K.
 *      > EMAIL: jkriza02@fesb.hr
 *
 *  > DOC: 16.12.2026.
 *
 >> PURPOSE: >--------------------------------------------<
 *
 *  Standalone C file, when compiled and ran it builds
 *  yabge.
 *
 >> LICENSE: @c MIT >-------------------------------------<
 *
 *  Copyright 2026 Joško K.
 *
 *  Permission is hereby granted, free of charge, to any
 *  person obtaining a copy of this software and
 *  associated documentation files (the “Software”), to
 *  deal in the Software without restriction, including
 *  without limitation the rights to use, copy, modify,
 *  merge, publish, distribute, sublicense, and/or sell
 *  copies of the Software, and to permit persons to whom
 *  the Software is furnished to do so, subject to the
 *  following conditions:
 *
 *  The above copyright notice and this permission notice
 *  shall be included in all copies or substantial
 *  portions of the Software.
 *
 *  THE SOFTWARE IS PROVIDED “AS IS”, WITHOUT WARRANTY
 *  OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT
 *  LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
 *  FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO
 *  EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE
 *  LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
 *  WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,
 *  ARISING FROM, OUT OF OR IN CONNECTION WITH THE
 *  SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 *  SOFTWARE.
 *
 << >--------------------------------------------------< */

#define NOB_IMPLEMENTATION

#include "nob.h"
#include <string.h>

/**
 >> SECTION: >-<
 *    Utility.
 << >----------< */

#define streq(string1, string2) \
    ( \
        strcmp(string1, string2) == 0 \
     && strlen(string1) == strlen(string2) \
    )

/**
 >> SECTION: >-----------------<
 *   Filenames, path constants.
 << >--------------------------< */

#define TEST_FOLDER     "test/"
#define TEST_BIN_FOLDER "test/bin/"

#define BUILD_FOLDER         "build/"
#define BUILD_RELEASE_FOLDER "build/release/"
#define BUILD_DEBUG_FOLDER   "build/debug/"

#define SRC_FOLDER      "src/"
#define LIB_FOLDER      "lib/"

/**
 >> SECTION: >--------------<
 *   Compiler configuration.
 << >-----------------------< */

// Realized you can just use -D to set
// custom parameters huh.
#ifndef CC
#define CC "clang"
#endif

#ifndef CC_FLAGS
#define CC_FLAGS "-Wall"
#endif

/**
 >> SECTION: >--------------<
 *   Command line interface.
 << >-----------------------< */

#define RECIPE_CLEAN      "clean"
#define RECIPE_BUILD_LIB  "build_lib"
#define RECIPE_BUILD_TEST "build_tests"
#define RECIPE_BUILD_BIN  "build_bin"

#define FLAG_DEBUG_LONG   "--debug"
#define FLAG_DEBUG_SHORT  "-d"


struct nob_cli {
    struct {
        bool clean; // Clean up everything, ran first.
        bool build_lib;
        bool build_tests;
        bool build_bin;
    } recipe;

    struct {
        bool debug;
    } flags;
};

int main(int argc, char **argv)
{
    NOB_GO_REBUILD_URSELF(argc, argv); // Its magical baby

    if(argc < 1) {
        nob_log(NOB_ERROR, "Please run this binary through a terminal.");
        return 1;
    }

    const char* nob_dir = nob_temp_dir_name(
        nob_temp_running_executable_path()
    );

    if(!nob_set_current_dir(nob_dir)) {
        nob_log(NOB_ERROR, "Cannot set PWD to the directory where the executable is located.");
        return 1;
    };

    // Parse CLI.
    struct nob_cli cli = {false};
    for(int i = 1; i < argc; i++)
    {
        if(streq(RECIPE_CLEAN, argv[i])) {
            cli.recipe.clean = true;
        }
        else if(streq(RECIPE_BUILD_LIB, argv[i])) {
            cli.recipe.build_lib = true;
        }
        else if(streq(RECIPE_BUILD_BIN, argv[i])) {
            cli.recipe.build_lib = true;
            cli.recipe.build_bin = true;
        }
        else if(streq(RECIPE_BUILD_TEST, argv[i])) {
            cli.recipe.build_lib   = true;
            cli.recipe.build_tests = true;
        }
        else if(
            streq(FLAG_DEBUG_LONG,  argv[i])
         || streq(FLAG_DEBUG_SHORT, argv[i])
        ) {
            cli.flags.debug = true;
        }
    }

    Procs procs = {0};

    if(cli.recipe.clean == true)
    {
        Nob_Cmd cmd = {0};

        nob_delete_directory_recursively(TEST_BIN_FOLDER);
        nob_delete_directory_recursively(BUILD_FOLDER);
    }

    // if(!nob_mkdir_if_not_exists(TEST_BIN_FOLDER)) return -1;
    // if(!nob_mkdir_if_not_exists(BUILD_FOLDER))    return -1;






}
