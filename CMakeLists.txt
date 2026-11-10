cmake_minimum_required(VERSION 4.2)
project(IFJ26 C)

set(CMAKE_C_STANDARD 11)

include_directories(.)

add_executable(IFJ26
        scanner.c
        scanner.h
        str_manage.c
        str_manage.h
        parser.c
        parser.h
        expressions.c
        expressions.h
        errors.c
        errors.h
        ast.c
        ast.h)
