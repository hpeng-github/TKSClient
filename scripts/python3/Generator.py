#!/usr/bin/env python3
# -*- coding: utf-8 -*-

"""
desc：根据.tks自动生成对应的结构
auth：hxp
date：20250510
"""

import sys
import argparse
from GeneratorClass import GeneratorClass

def generatorClass(args):
    obj = GeneratorClass(args)
    obj.generator()

def generator_enum(args):
    obj = generator_enum(args)
    obj.generator()

def generator_server(args):
    obj = generator_server(args)
    obj.generator()

def generator_client(args):
    obj = generator_client(args)
    obj.generator()

def generator_tks(args):
    print(args)
    if 'CLASS' == args.type:
        generatorClass(args)
    elif 'ENUM' == args.type:
        generator_enum(args)
    elif 'SERVER' == args.type:
        generator_server(args)
    elif 'CLIENT' == args.type:
        generator_client(args)

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("type", help='文件类型')
    parser.add_argument("input", help='输入文件路径')
    parser.add_argument("output", help='输出文件路径')

    args = parser.parse_args()
    generator_tks(args)

if __name__ == '__main__':
    main()
