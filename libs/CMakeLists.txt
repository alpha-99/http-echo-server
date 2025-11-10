# 用于收集当前目录下所有的源文件名称，并将这些名称存储到变量DIR_LIB_SRCS中
aux_source_directory(. DIR_LIB_SRCS)
# 将收集而来的源文件将被一起编译，并生成名为core的静态库
add_library(core STATIC ${DIR_LIB_SRCS})