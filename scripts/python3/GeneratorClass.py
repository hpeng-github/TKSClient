#!/usr/bin/env python3
# -*- coding: utf-8 -*-

"""
desc：根据.tks自动生成c++类
auth：hxp
date：20250521
"""

import os
import sys
import traceback
from pathlib import Path
from GeneratorBase import *

class GeneratorClass():
    def __init__(self, args):
        self.__args = args

    # 生成.h文件
    def genHpp(self, ps):
        hppPath = os.path.join(self.__args.output, f'tks_{ps.prop.serviceName}.h')
        print(hppPath)

        content = f'#include "tks_{ps.prop.serviceName}_Def.h"\n'
        content += '\n'.join([f'#include <{inc}>' for inc in ps.prop.hppIncludes])
        content += '\n\n'
        content += f'namespace {ps.prop.nameSpace}\n{{\n'
        content += textwrap.indent(ps.genClassIDs(), '    ')
        content += textwrap.indent(ps.genClassHpp(), '    ')
        content += f'}} // {ps.prop.nameSpace} \n'

        content = ps.jointHppHeader(content)
        ps.saveToFile(hppPath, content)

    def genCpp(self, ps):
        cppPath = os.path.join(self.__args.output, f'tks_{ps.prop.serviceName}.cpp')
        print(cppPath)

        content = f'#include "tks_{ps.prop.serviceName}.h"\n'
        content += '\n'.join([f'#include <{inc}>' for inc in ps.prop.cppIncludes])
        content += '\n\n'
        content += f'namespace {ps.prop.nameSpace}\n{{\n'
        content += textwrap.indent(ps.genClassCpp(), '    ')
        content += f'}} // {ps.prop.nameSpace} \n'

        content = ps.jointCppHeader(content)
        ps.saveToFile(cppPath, content)

    def genDef(self, ps):
        defPath = os.path.join(self.__args.output, f'tks_{ps.prop.serviceName}_Def.h')
        print(defPath)

        content = f'#include "tks_{ps.prop.serviceName}.h"\n'
        content += '\n\n'
        content += f'namespace {ps.prop.nameSpace}\n{{\n'
        content += textwrap.indent(ps.genClassDef(), '    ')
        content += f'}} // {ps.prop.nameSpace} \n'

        content = ps.jointDefHeader(content)
        ps.saveToFile(defPath, content)

    def generator(self):
        try:
            with open(self.__args.input, mode='r', encoding='utf-8') as f:
                content = f.read()
                ps = TKSParser(ETksType.CLASS)
                if ps.parser(content):
                    print("解析成功")
                    self.genHpp(ps)
                    self.genCpp(ps)
                    self.genDef(ps)
                else:
                    print("解析失败")

        except Exception as e:
            print(f'{self.__args.input} 文件或文件路径异常，无法打开: {e}')
            traceback.print_exc()

        path = Path(self.__args.input)
        fileName = path.name  # 或 os.path.basename(self.__args.input)