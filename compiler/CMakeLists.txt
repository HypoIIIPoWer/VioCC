# 1. 指定 CMake 最低版本要求
cmake_minimum_required(VERSION 3.20)

# 2. 定义项目名称和语言（这里是 C 语言）
project(vcc LANGUAGES C)

# 3. 设置 C 语言标准（可选，但推荐）
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)        # 禁用 gnu11 扩展，严格使用 -std=c11

# 4. 【关键】生成供 clangd 使用的 compile_commands.json
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# 5. 指定要生成的可执行文件及其源文件
add_executable(vcc src/main.c src/bufferpool.c src/lexer.c src/parser.c src/code.c src/interpreter.c src/symboltable.c src/arena.c src/analyzier.c src/genarator.c)

# 6. 添加头文件搜索路径
target_include_directories(vcc PRIVATE include)


