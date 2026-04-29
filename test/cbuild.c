#define CBUILD_IMPLEMENTATION
#define CBUILD_NO_PREFIX
#include "./cbuild.h"

#define BUILD "build"
#define SRC   "src"

int main(int argc, char **argv)
{
    BOOTSTRAP(argc, argv);
    
    NO_LOG(MKDIRS(BUILD));
    Files sources = ALL_FILES_WITH_EXT(SRC, "c");
    FILE_ITER(&sources, file, {
       const char *output = PATH(BUILD, file_with_ext(file.name, "o"));
       CC("-Wall", "-Werror", "-c", file.fname, "-o", output);
    });
}
