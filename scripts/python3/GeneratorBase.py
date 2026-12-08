#!/usr/bin/env python3
# -*- coding: utf-8 -*-

"""
desc：基类
auth：hxp
date：20250522
"""

from dataclasses import fields
import os
import re
import codecs
import string
from this import s
import traceback
import textwrap
from enum import Enum

class ETksType(Enum):
    CLASS = 1
    ENUM = 2
    SERVER = 3
    CLIENT = 3

class EDataType(Enum):
    TK_DATA_TYPE_BOOL      = (1,   'bool',             ['b', 'B'])
    TK_DATA_TYPE_INT       = (2,   'r_int32',          ['i', 'I'])
    TK_DATA_TYPE_INT8      = (3,   'r_int8',           ['i8'])
    TK_DATA_TYPE_UINT8     = (4,   'r_uint8',          ['ui8'])
    TK_DATA_TYPE_INT16     = (5,   'r_int16',          ['i16'])
    TK_DATA_TYPE_UINT16    = (6,   'r_uint16',         ['ui16'])
    TK_DATA_TYPE_INT32     = (7,   'r_int32',           ['i32'])
    TK_DATA_TYPE_UINT32    = (8,   'r_uint32',           ['ui32'])
    TK_DATA_TYPE_INT64     = (9,   'r_int64',            ['i64'])
    TK_DATA_TYPE_UINT64    = (10,  'r_uint64',           ['ui64', 'ull'])
    TK_DATA_TYPE_ENUM      = (11,  'enum',             ['e', 'E'])
    TK_DATA_TYPE_STRING    = (12,  'string',           ['s', 'S'])
    TK_DATA_TYPE_FLOAT     = (13,  'float',            ['f', 'F'])
    TK_DATA_TYPE_DOUBLE    = (14,  'double',           ['d', 'D'])
    TK_DATA_TYPE_IDATA     = (15,  'idata',            ['idata'])
    TK_DATA_TYPE_CHAR      = (16,  'char',             ['c', 'C'])
    TK_DATA_TYPE_CHARARRAY = (17,  'chararray',        ['ca'])

    TK_DATA_TYPE_VECTOR    = (100, 'vector',           ['vec'])
    TK_DATA_TYPE_VBOOL     = (101, 'vector<bool>',     ['vb'])
    TK_DATA_TYPE_VINT      = (102, 'vector<r_int32>',  ['vi'])
    TK_DATA_TYPE_VINT8     = (103, 'vector<r_int8>',   ['vi8'])
    TK_DATA_TYPE_VUINT8    = (104, 'vector<r_uint8>',  ['vui8'])
    TK_DATA_TYPE_VINT16    = (105, 'vector<r_int16>',  ['vi16'])
    TK_DATA_TYPE_VUINT16   = (106, 'vector<r_uint16>', ['vui16'])
    TK_DATA_TYPE_VINT32    = (107, 'vector<r_int32>',    ['vi32'])
    TK_DATA_TYPE_VUINT32   = (108, 'vector<r_uint32>',   ['vui32'])
    TK_DATA_TYPE_VINT64    = (109, 'vector<r_int64>',    ['vi64'])
    TK_DATA_TYPE_VUINT64   = (110, 'vector<r_uint64>',   ['vui64'])
    TK_DATA_TYPE_VENUM     = (111, 'vector<enum>',     ['ve'])
    TK_DATA_TYPE_VSTRING   = (112, 'vector<string>',   ['vs'])
    TK_DATA_TYPE_VDOUBLE   = (113, 'vector<double>',   ['vd'])
    TK_DATA_TYPE_VIDATA    = (114, 'vector<idata>',    ['vidata'])

    TK_DATA_TYPE_SET       = (200, 'set',              ['set'])
    TK_DATA_TYPE_SBOOL     = (201, 'set<bool>',        ['sb'])
    TK_DATA_TYPE_SINT      = (202, 'set<r_int32>',     ['si'])
    TK_DATA_TYPE_SINT8     = (203, 'set<r_int8>',      ['si8'])
    TK_DATA_TYPE_SUINT8    = (204, 'set<r_uint8>',     ['sui8'])
    TK_DATA_TYPE_SINT16    = (205, 'set<r_int16>',     ['si16'])
    TK_DATA_TYPE_SUINT16   = (206, 'set<r_uint16>',    ['sui16'])
    TK_DATA_TYPE_SINT32    = (207, 'set<r_int32>',       ['si32'])
    TK_DATA_TYPE_SUINT32   = (208, 'set<r_uint32>',      ['sui32'])
    TK_DATA_TYPE_SINT64    = (209, 'set<r_int64>',       ['si64'])
    TK_DATA_TYPE_SUINT64   = (210, 'set<r_uint64>',      ['sui64'])
    TK_DATA_TYPE_SENUM     = (211, 'set<enum>',        ['se'])
    TK_DATA_TYPE_SSTRING   = (212, 'set<string>',      ['ss'])
    TK_DATA_TYPE_SDOUBLE   = (213, 'set<double>',      ['sd'])
    TK_DATA_TYPE_SIDATA    = (214, 'set<idata>',       ['sidata'])

    TK_DATA_TYPE_MAP       = (300, 'map',                  ['map'])

    # map<string, T>
    TK_DATA_TYPE_MSBOOL    = (301, 'map<string,bool>',     ['msb'])
    TK_DATA_TYPE_MSINT     = (302, 'map<string,r_int32>',  ['msi'])
    TK_DATA_TYPE_MSINT32   = (303, 'map<string,r_int32>',  ['msi32'])
    TK_DATA_TYPE_MSUINT32  = (304, 'map<string,r_uint32>', ['msui32'])
    TK_DATA_TYPE_MSINT64   = (305, 'map<string,r_int64>',  ['msi64'])
    TK_DATA_TYPE_MSUINT64  = (306, 'map<string,r_uint64>', ['msui64'])
    TK_DATA_TYPE_MSDOUBLE  = (307, 'map<string,double>',   ['msd'])
    TK_DATA_TYPE_MSSTRING  = (308, 'map<string,string>',   ['mss'])
    TK_DATA_TYPE_MSIDATA   = (309, 'map<string,idata>',    ['msidata'])

    # map<r_int32, T>
    TK_DATA_TYPE_MIDOUBLE  = (320, 'map<r_int32,double>',  ['mid'])
    TK_DATA_TYPE_MIINT     = (321, 'map<r_int32,r_int32>', ['mii'])
    TK_DATA_TYPE_MISTRING  = (322, 'map<r_int32,string>',  ['mis'])
    TK_DATA_TYPE_MIINT64   = (323, 'map<r_int32,r_int64>', ['mii64'])
    TK_DATA_TYPE_MIUINT64  = (324, 'map<r_int32,r_uint64>',['miu64'])
    TK_DATA_TYPE_MIIDATA   = (325, 'map<r_int32,idata>',   ['miidata'])

    # map<r_int64, T>
    TK_DATA_TYPE_MI64DOUBLE= (330, 'map<r_int64,double>',  ['mi64d'])
    TK_DATA_TYPE_MI64INT   = (331, 'map<r_int64,r_int32>', ['mi64i'])
    TK_DATA_TYPE_MI64STRING= (332, 'map<r_int64,string>',  ['mi64s'])
    TK_DATA_TYPE_MI64IDATA = (333, 'map<r_int64,idata>',   ['mi64idata'])

    # map<r_uint64, T>
    TK_DATA_TYPE_MU64DOUBLE= (340, 'map<r_uint64,double>',  ['mu64d'])
    TK_DATA_TYPE_MU64INT   = (341, 'map<r_uint64,r_int32>',['mu64i'])
    TK_DATA_TYPE_MU64STRING= (342, 'map<r_uint64,string>',  ['mu64s'])
    TK_DATA_TYPE_MU64IDATA = (343, 'map<r_uint64,idata>',   ['mu64idata'])

    TK_DATA_TYPE_BASIC     = (900, 'base',             ['base'])
    TK_DATA_TYPE_OBJ       = (901, 'obj',              ['obj'])
    TK_DATA_TYPE_PTR       = (902, 'ptr',              ['ptr'])

    def __init__(self, value, desc, abbrs):
        self._value_ = value
        self.desc = desc
        self.abbrs = abbrs

class EStateMachine(Enum):
    NONE = 0
    NAMESPACE = 1
    SERVERNAME = 2
    EXPORTMACRO = 3
    HPPINCLUDESBEGIN = 4
    HPPINCLUDESEND = 5
    CPPINCLUDESBEGIN = 6
    CPPINCLUDESEND = 7
    DEFINCLUDESBEGIN = 8
    DEFINCLUDESEND = 9
    PROTOINCLUDESBEGIN = 10
    PROTOINCLUDESEND = 11
    STRUCTSBEGIN = 12
    STRUCTSID = 13
    STRUCTSPROP = 14
    STRUCTSFIELD = 15
    STRUCTSEND = 16
    STRUCTSBASE = 17   # 解析 base: 行
    STRUCTALIAS = 18   # 解析 alias: 行

    def __lt__(self, other):
        if isinstance(other, EStateMachine):
            return self.value < other.value
        return NotImplemented

g_types = {abbr: dtype for dtype in EDataType for abbr in dtype.abbrs}

# 序列化 TypeID 映射：.tks 类型缩写 → TypeID 常量名
TYPE_ID_MAP = {
    'b': 'TYPE_ID_BOOL', 'B': 'TYPE_ID_BOOL',
    'i': 'TYPE_ID_INT', 'I': 'TYPE_ID_INT',
    'i8': 'TYPE_ID_INT8',
    'ui8': 'TYPE_ID_UINT8',
    'i16': 'TYPE_ID_INT16',
    'ui16': 'TYPE_ID_UINT16',
    'i32': 'TYPE_ID_INT32',
    'ui32': 'TYPE_ID_UINT32',
    'i64': 'TYPE_ID_INT64',
    'ui64': 'TYPE_ID_UINT64', 'ull': 'TYPE_ID_UINT64',
    'd': 'TYPE_ID_DOUBLE', 'D': 'TYPE_ID_DOUBLE',
    'f': 'TYPE_ID_DOUBLE', 'F': 'TYPE_ID_DOUBLE',
    's': 'TYPE_ID_STRING', 'S': 'TYPE_ID_STRING',
    'c': 'TYPE_ID_CHAR', 'C': 'TYPE_ID_CHAR',
    'e': 'TYPE_ID_INT', 'E': 'TYPE_ID_INT',
    # MAP（key/val 类型由 keyTypeIDOf/valTypeIDOf 解析 desc）
    'msb': 'TYPE_ID_MAP', 'msi': 'TYPE_ID_MAP', 'msi32': 'TYPE_ID_MAP',
    'msui32': 'TYPE_ID_MAP', 'msi64': 'TYPE_ID_MAP', 'msui64': 'TYPE_ID_MAP',
    'msd': 'TYPE_ID_MAP', 'mss': 'TYPE_ID_MAP', 'msidata': 'TYPE_ID_MAP',
    'mid': 'TYPE_ID_MAP', 'mii': 'TYPE_ID_MAP', 'mis': 'TYPE_ID_MAP',
    'mii64': 'TYPE_ID_MAP', 'miu64': 'TYPE_ID_MAP', 'miidata': 'TYPE_ID_MAP',
    'mi64d': 'TYPE_ID_MAP', 'mi64i': 'TYPE_ID_MAP', 'mi64s': 'TYPE_ID_MAP',
    'mi64idata': 'TYPE_ID_MAP',
    'mu64d': 'TYPE_ID_MAP', 'mu64i': 'TYPE_ID_MAP', 'mu64s': 'TYPE_ID_MAP',
    'mu64idata': 'TYPE_ID_MAP',
}

# C++ 类型 → ByteBuffer 写入方法
CPP_WRITE_MAP = {
    'bool': 'writeBool', 'int': 'writeInt32',
    'r_int32': 'writeInt32', 'r_uint32': 'writeUInt32',
    'r_int64': 'writeInt64', 'r_uint64': 'writeUInt64',
    'double': 'writeDouble', 'string': 'writeString',
    'r_uint8': 'writeUInt8', 'r_uint16': 'writeUInt16',
    'char': 'writeChar',
}

# C++ 类型 → ByteBuffer 读取方法
CPP_READ_MAP = {
    'bool': 'readBool', 'int': 'readInt32',
    'r_int32': 'readInt32', 'r_uint32': 'readUInt32',
    'r_int64': 'readInt64', 'r_uint64': 'readUInt64',
    'double': 'readDouble', 'string': 'readString',
    'r_uint8': 'readUInt8', 'r_uint16': 'readUInt16',
    'char': 'readChar',
}

class TKSField:
    def __init__(self):
        self.vname = ""     # 字段名
        self.cname = ""     # 中文名
        self.type = ""      # 字段类型
        self.isKey = False  # 是否作为唯一标识
        self.remark = ""    # 备注
        self.fid = -1       # 字段序号（-1=按位置自增）

    def ftype(self):
        if self.type in g_types:
            return g_types[self.type].desc
        return self.type

    def rtype(self):
        if self.type in g_types:
            return EDataType.TK_DATA_TYPE_BASIC
        elif self.type.endswith('Ptr'):
            return EDataType.TK_DATA_TYPE_PTR
        else:
            return EDataType.TK_DATA_TYPE_OBJ

    def tname(self):
        return self.vname.removeprefix('m_')

class TKSClass:
    def __init__(self, name=""):
        self.name = name
        self.id = -1
        self.remark = ""
        self.attribute = []
        self.fields = []
        self.base = ""   # 基类名称，空表示继承 tks::IData
        self.alias = ""  # 别名，生成 using alias = ClassName

    def keyNames(self):
        results = []
        for f in self.fields:
            if f.isKey:
                results.append(f.vname)
        return ", ".join(results)

    def keyTNames(self):
        results = []
        for f in self.fields:
            if f.isKey:
                results.append(f.tname())
        return ", ".join(results)

    def keyParams(self):
        results = []
        for f in self.fields:
            if f.isKey:
                results.append(f"const {f.ftype()}& {f.tname()}")
        return ", ".join(results)

    def defaultValues(self):
        results = []
        for f in self.fields:
            if f.type in ['i', 'I', 'd', 'D', 'b', 'B', 'i8', 'ui8', 'i16', 'ui16', 'i32', 'ui32', 'i64', 'ui64', 'ull']:
                results.append(f"{f.vname}(tku::defaultValue<{f.ftype()}>())")
        return "\n    , ".join(results)

    def duplicateValues(self):
        results = []
        for f in self.fields:
            results.append(f"{f.vname}(right.{f.vname})")
        return "\n    , ".join(results)

    def keyBuffer(self):
        lines = []
        n = len(self.fields)
        for f in self.fields:
            if f.isKey:
                type = f.rtype()
                if EDataType.TK_DATA_TYPE_PTR == type:
                    lines.append(f'if(NULL != f.vname) {{{f.vname}->keyBuffer(buf)}};')
                elif EDataType.TK_DATA_TYPE_OBJ == type:
                    lines.append(f'{f.vname}.keyBuffer(buf);')
                else:
                    lines.append(f'fmt::format_to(back_inserter(buf), "{{}}", {f.vname});')
        result = '\n    fmt::format_to(back_inserter(buf), "{}", TK_SPLITTER);\n    '.join(lines)
        return f"    {result}\n" if lines else ''

    def genKeyBuffer(self):
        lines = []
        n = len(self.fields)
        for f in self.fields:
            if f.isKey:
                type = f.rtype()
                if EDataType.TK_DATA_TYPE_PTR == type:
                    lines.append(f'if(NULL != f.vname) {{{f.tname()}->keyBuffer(buf)}};')
                elif EDataType.TK_DATA_TYPE_OBJ == type:
                    lines.append(f'{f.tname()}.keyBuffer(buf);')
                else:
                    lines.append(f'fmt::format_to(back_inserter(buf), "{{}}", {f.tname()});')
        result = '\n    fmt::format_to(back_inserter(buf), "{}", TK_SPLITTER);\n    '.join(lines)
        return f"    {result}\n" if lines else ''

class TKSProperty:
    def __init__(self):
        self.nameSpace = "" # 命名空间 
        self.serviceName = "" # 服务名称
        self.exportMacro = "" # DLL导出宏

        self.hppIncludes = []   # .h文件需要包含的头文件
        self.cppIncludes = []   # .cpp文件需要包含的头文件
        self.defIncludes = []   # def需要包含的头文件
        self.protoIncludes = [] # .proto需要包含的头文件

        self.structs = {}  # key=class名，value=TKSClass对象

    def defValues(self):
        lines = []
        for _, s in self.structs.items():
            lines.append(f'class {s.name};\nusing {s.name}Ptr = boost::shared_ptr<{s.name}>;\n')
        return "\n".join(lines)

class TKSParser:
    def __init__(self, type):
        self.prop = TKSProperty()
        self.attribute = set()
        self.__tksType = ETksType.CLASS
        self.__currentClass = ""
        if type == "ENUM":
            self.__tksType = ETksType.ENUM
        elif type == "SERVER":
            self.__tksType = ETksType.SERVER
        elif type == "CLIENT":
            self.__tksType = ETksType.CLIENT

    def genClassIDs(self):
        result = "// class id\n"
        result += "enum\n"
        result += "{\n"
        result += "\n".join([f"    TKS_{v.name} = {v.id}," for _, v in self.prop.structs.items()])
        result += "\n};\n\n"
        return result

    def _getKeyFields(self, cls):
        """递归收集类及其所有基类的 key 字段（基类在前）。"""
        results = []
        if cls.base and cls.base in self.prop.structs:
            results.extend(self._getKeyFields(self.prop.structs[cls.base]))
        for f in cls.fields:
            if f.isKey:
                results.append(f)
        return results

    def _getKeyParams(self, cls):
        """获取包含基类在内的 key 参数声明。"""
        results = []
        for f in self._getKeyFields(cls):
            results.append(f"const {f.ftype()}& {f.tname()}")
        return ", ".join(results)

    def _getKeyTNames(self, cls):
        """获取包含基类在内的 key 参数名。"""
        results = []
        for f in self._getKeyFields(cls):
            results.append(f.tname())
        return ", ".join(results)

    def _getKeyVNames(self, cls):
        """获取包含基类在内的 key 成员名。"""
        results = []
        for f in self._getKeyFields(cls):
            results.append(f.vname)
        return ", ".join(results)

    # ---- 序列化代码生成辅助 ----

    def typeIDOf(self, field):
        """Map field type abbreviation to TypeID constant name."""
        t = field.type
        if t in TYPE_ID_MAP:
            return TYPE_ID_MAP[t]
        if t in g_types:
            dt = g_types[t]
            if 100 <= dt._value_ <= 114:
                return 'TYPE_ID_VECTOR'
            if 200 <= dt._value_ <= 214:
                return 'TYPE_ID_SET'
        rt = field.rtype()
        if rt == EDataType.TK_DATA_TYPE_PTR:
            return 'TYPE_ID_PTR'
        if rt == EDataType.TK_DATA_TYPE_OBJ:
            return 'TYPE_ID_OBJECT'
        return 'TYPE_ID_INVALID'

    def elemTypeIDOf(self, field):
        """容器字段元素 TypeID 常量名。"""
        t = field.type
        if t in g_types:
            dt = g_types[t]
            elem_map = {
                'vector<bool>': 'TYPE_ID_BOOL',
                'vector<int>': 'TYPE_ID_INT',
                'vector<r_int32>': 'TYPE_ID_INT32',
                'vector<r_uint32>': 'TYPE_ID_UINT32',
                'vector<r_int64>': 'TYPE_ID_INT64',
                'vector<r_uint64>': 'TYPE_ID_UINT64',
                'vector<double>': 'TYPE_ID_DOUBLE',
                'vector<string>': 'TYPE_ID_STRING',
                'vector<idata>': 'TYPE_ID_OBJECT',
                'set<bool>': 'TYPE_ID_BOOL',
                'set<int>': 'TYPE_ID_INT',
                'set<r_int32>': 'TYPE_ID_INT32',
                'set<r_uint32>': 'TYPE_ID_UINT32',
                'set<r_int64>': 'TYPE_ID_INT64',
                'set<r_uint64>': 'TYPE_ID_UINT64',
                'set<double>': 'TYPE_ID_DOUBLE',
                'set<string>': 'TYPE_ID_STRING',
                'set<idata>': 'TYPE_ID_OBJECT',
            }
            return elem_map.get(dt.desc, 'TYPE_ID_INVALID')
        return 'TYPE_ID_INVALID'

    def keyTypeIDOf(self, field):
        """MAP 字段 key 的 TypeID 常量名，从 desc 解析。"""
        t = field.type
        if t in g_types:
            dt = g_types[t]
            desc = dt.desc
            if desc.startswith('map<'):
                key_str = desc[4:desc.index(',')]
                key_map = {
                    'string': 'TYPE_ID_STRING', 'int': 'TYPE_ID_INT',
                    'r_int32': 'TYPE_ID_INT32', 'r_uint32': 'TYPE_ID_UINT32',
                    'r_int64': 'TYPE_ID_INT64', 'r_uint64': 'TYPE_ID_UINT64',
                }
                return key_map.get(key_str.strip(), 'TYPE_ID_INVALID')
        return 'TYPE_ID_INVALID'

    def valTypeIDOf(self, field):
        """MAP 字段 value 的 TypeID 常量名，从 desc 解析。"""
        t = field.type
        if t in g_types:
            dt = g_types[t]
            desc = dt.desc
            if desc.startswith('map<'):
                val_str = desc[desc.index(',')+1:desc.rindex('>')]
                val_map = {
                    'double': 'TYPE_ID_DOUBLE', 'int': 'TYPE_ID_INT',
                    'string': 'TYPE_ID_STRING', 'bool': 'TYPE_ID_BOOL',
                    'r_int32': 'TYPE_ID_INT32', 'r_uint32': 'TYPE_ID_UINT32',
                    'r_int64': 'TYPE_ID_INT64', 'r_uint64': 'TYPE_ID_UINT64',
                    'idata': 'TYPE_ID_OBJECT',
                }
                return val_map.get(val_str.strip(), 'TYPE_ID_INVALID')
        return 'TYPE_ID_INVALID'

    def serializeCondition(self, field):
        """Return C++ condition for whether a field should be in bitmap."""
        rt = field.rtype()
        if rt == EDataType.TK_DATA_TYPE_OBJ:
            return 'true'
        if rt == EDataType.TK_DATA_TYPE_PTR:
            return f'{field.vname} != nullptr'
        ft = field.ftype()
        if ft == 'string':
            return f'!{field.vname}.empty()'
        return f'!tku::isInvalidValue({field.vname})'

    def hasProtoBase(self, cls):
        """Check if class has a proto base class."""
        if not cls.base or cls.base not in self.prop.structs:
            return False
        return 'proto' in self.prop.structs[cls.base].attribute

    def assignFids(self):
        """Assign fids to all proto class fields (auto-increment if not specified)."""
        for _, cls in self.prop.structs.items():
            if 'proto' not in cls.attribute:
                continue
            nextFid = 0
            for f in cls.fields:
                if f.fid < 0:
                    f.fid = nextFid
                nextFid = f.fid + 1

    def genProtoHppSchema(self, c):
        """Schema 相关声明（放在构造函数之后、Key 之前）"""
        s = '\n'
        s += '    // ---- Schema ----\n'
        s += '    static const std::vector<tku::ProtoFieldInfo> s_protoFields;\n'
        s += '    static r_uint8 schemaLevelCount();\n'
        s += '    static void writeSchemaLevels(tku::ByteBuffer& buf);\n'
        s += '    static void writeSchemaLevel(tku::ByteBuffer& buf);\n'
        s += '    static void writeSchemaHeader(tku::ByteBuffer& buf);\n'
        s += '    static tku::SchemaContext readSchemaHeader(tku::ByteBuffer& buf);\n'
        s += '    virtual std::vector<tku::ProtoLevel> getProtoLevels() const override;\n'
        s += '    virtual IDataPtr createInstance() const override;\n'
        return s

    def genProtoHppSerialize(self, c):
        """序列化方法已移至 IData 基类泛型实现，子类不再声明"""
        return ''

    def genProtoHppFieldIds(self, c):
        """字段 ID 常量（放在字段之后）"""
        s = '\n'
        s += '    // ---- 字段 ID ----\n'
        for f in c.fields:
            s += f'    static constexpr int TKSF_{f.vname} = TKS_{c.name} * 1000 + {f.fid};'
            s += f'  // {f.ftype()}\n'
        return s

    def genProtoCpp(self, c):
        """Generate .cpp additions for a proto class."""
        s = ''
        nfields = len(c.fields)

        # ---- 静态字段表（带 offset + typeID/elemTypeID/keyTypeID/valTypeID） ----
        s += f'// ---- {c.name} 序列化 ----\n\n'
        s += f'const std::vector<tku::ProtoFieldInfo> {c.name}::s_protoFields = {{\n'
        for i, f in enumerate(c.fields):
            fieldId = c.id * 1000 + f.fid
            typeID = self.typeIDOf(f)
            elemTypeID = self.elemTypeIDOf(f)
            keyTypeID = self.keyTypeIDOf(f)
            valTypeID = self.valTypeIDOf(f)
            s += f'    {{{fieldId}, offsetof({c.name}, {f.vname}), tku::{typeID}, tku::{elemTypeID}, tku::{keyTypeID}, tku::{valTypeID}}},'
            s += f'  // {f.vname}\n'
        s += '};\n\n'

        # ---- schemaLevelCount ----
        s += f'r_uint8 {c.name}::schemaLevelCount()\n{{\n'
        if self.hasProtoBase(c):
            s += f'    return 1 + {c.base}::schemaLevelCount();\n'
        else:
            s += '    return 1;\n'
        s += '}\n\n'

        # ---- writeSchemaLevels ----
        s += f'void {c.name}::writeSchemaLevels(tku::ByteBuffer& buf)\n{{\n'
        if self.hasProtoBase(c):
            s += f'    {c.base}::writeSchemaLevels(buf);\n'
        s += '    writeSchemaLevel(buf);\n'
        s += '}\n\n'

        # ---- writeSchemaLevel ----
        s += f'void {c.name}::writeSchemaLevel(tku::ByteBuffer& buf)\n{{\n'
        s += f'    buf.writeUInt32({c.id});\n'
        s += f'    buf.writeUInt8({nfields});\n'
        for i, f in enumerate(c.fields):
            fieldId = c.id * 1000 + f.fid
            typeID = self.typeIDOf(f)
            s += f'    buf.writeUInt32({fieldId});\n'
            s += f'    buf.writeUInt8(tku::{typeID});\n'
            if typeID == 'TYPE_ID_OBJECT':
                obj_cls = self.prop.structs.get(f.type)
                if obj_cls and 'proto' in obj_cls.attribute:
                    s += f'    buf.writeUInt8({f.type}::schemaLevelCount());\n'
                    s += f'    {f.type}::writeSchemaLevels(buf);\n'
            elif typeID in ('TYPE_ID_VECTOR', 'TYPE_ID_SET'):
                elemTypeID = self.elemTypeIDOf(f)
                s += f'    buf.writeUInt8(tku::{elemTypeID});\n'
            elif typeID == 'TYPE_ID_MAP':
                keyTypeID = self.keyTypeIDOf(f)
                valTypeID = self.valTypeIDOf(f)
                s += f'    buf.writeUInt8(tku::{keyTypeID});\n'
                s += f'    buf.writeUInt8(tku::{valTypeID});\n'
        s += '}\n\n'

        # ---- writeSchemaHeader ----
        s += f'void {c.name}::writeSchemaHeader(tku::ByteBuffer& buf)\n{{\n'
        s += '    buf.writeUInt8(schemaLevelCount());\n'
        s += '    writeSchemaLevels(buf);\n'
        s += '}\n\n'

        # ---- readSchemaHeader ----
        s += f'tku::SchemaContext {c.name}::readSchemaHeader(tku::ByteBuffer& buf)\n{{\n'
        s += '    tku::SchemaContext ctx;\n'
        s += '    tku::readRawSchema(buf, ctx);\n'
        s += '    return ctx;\n'
        s += '}\n\n'

        # ---- getProtoLevels ----
        s += f'std::vector<tku::ProtoLevel> {c.name}::getProtoLevels() const\n{{\n'
        if self.hasProtoBase(c):
            s += f'    std::vector<tku::ProtoLevel> levels = {c.base}::getProtoLevels();\n'
        else:
            s += '    std::vector<tku::ProtoLevel> levels;\n'
        s += f'    levels.push_back({{s_protoFields.data(), static_cast<r_uint16>(s_protoFields.size()), {c.id}}});\n'
        s += '    return levels;\n'
        s += '}\n\n'

        # ---- createInstance ----
        s += f'IDataPtr {c.name}::createInstance() const\n{{\n'
        s += f'    return boost::make_shared<{c.name}>();\n'
        s += '}\n\n'

        return s

    def genClassHpp(self):
        result = "// class defines\n"
        structs = []
        for _, c in self.prop.structs.items():
            keyParams = self._getKeyParams(c)
            baseClass = c.base if c.base else "tks::IData"
            struct = "" if "" == c.remark else f"// {c.remark}" 
            struct += f"class {self.prop.exportMacro} {c.name} : public {baseClass}\n"
            struct += "{\n"
            struct += "public:\n"
            struct += f"    {c.name}();\n"
            struct += f"    {c.name}(const {c.name}& right);\n"
            struct += f"    {c.name}& operator=(const {c.name}& right);\n"
            struct += f"    ~{c.name}();\n\n"
            if 'proto' in c.attribute:
                struct += self.genProtoHppSchema(c)
            struct += "\n    // ---- 数据排重 ----\n"
            struct += f"    static string genKey({keyParams});\n"
            struct += f"    static r_uint64 genHashKey({keyParams + ', ' if keyParams else ''}r_uint64 h = 0);\n"
            struct += f"    virtual r_uint64 getHashKey() const;\n"
            struct += f"    virtual fmt::memory_buffer& keyBuffer(fmt::memory_buffer& buf) const;\n"
            if 'proto' in c.attribute:
                struct += self.genProtoHppSerialize(c)
            struct += "\n"

            for f in c.fields:
                struct += f"    {f.ftype()} {f.vname};{' // ' + f.remark if f.remark else ''}\n"
            if 'proto' in c.attribute:
                struct += self.genProtoHppFieldIds(c)
            struct += "};\n"
            structs.append(struct)
        result += "\n".join(structs)
        return result

    def genCppComment(self, name, tag = 'class', width = 72):
        border = '/' + '*' * (width - 2) + '/'
        content = f"/* {tag} {name}".ljust(width - 1) + '*'
        return f"{border}\n{content}\n{border}\n"

    def genClassCpp(self):
        structs = []
        for _, c in self.prop.structs.items():
            defaults = c.defaultValues()
            duplicates = c.duplicateValues()
            # 包含基类的 key 信息
            keyParams = self._getKeyParams(c)
            keyTNames = self._getKeyTNames(c)
            keyVNames = self._getKeyVNames(c)
            ownKeyNames = c.keyNames()  # 仅自身 key 字段
            hasBase = bool(c.base) and c.base in self.prop.structs
            struct = self.genCppComment(c.name)

            # 默认构造函数
            struct += f'{c.name}::{c.name}()\n'
            if hasBase:
                struct += f'    : {c.base}()'
                if defaults:
                    struct += f'\n    , {defaults}'
                struct += '\n'
            else:
                struct += f'    : {defaults}\n' if defaults else ''
            struct += '{\n'
            struct += '\n'
            struct += '}\n\n'

            # 拷贝构造函数
            struct += f'{c.name}::{c.name}(const {c.name}& right)\n'
            if hasBase:
                struct += f'    : {c.base}(right)'
                if duplicates:
                    struct += f'\n    , {duplicates}'
                struct += '\n'
            else:
                struct += f'    : {duplicates}\n' if duplicates else ''
            struct += '{\n'
            struct += '\n'
            struct += '}\n\n'

            # operator=
            struct += f'{c.name}& {c.name}::operator=(const {c.name}& right)\n'
            struct += '{\n'
            struct += '    if (this == &right) return *this;\n'
            if hasBase:
                struct += f'    {c.base}::operator=(right);\n'
            for f in c.fields:
                struct += f'    {f.vname} = right.{f.vname};\n'
            struct += '    return *this;\n'
            struct += '}\n\n'

            # genKey — 有基类且自身无 key 字段时委托基类
            struct += f"string {c.name}::genKey({keyParams})\n"
            struct += '{\n'
            if hasBase and not ownKeyNames:
                struct += f'    return {c.base}::genKey({keyTNames});\n'
            else:
                struct += f'    fmt::memory_buffer buf;\n'
                struct += c.genKeyBuffer()
                struct += f'    return fmt::to_string(buf);\n'
            struct += '}\n\n'

            # genHashKey
            struct += f'r_uint64 {c.name}::genHashKey({keyParams + ", " if keyParams else ""}r_uint64 h /* = 0*/)\n'
            struct += '{\n'
            if hasBase and not ownKeyNames:
                struct += f'    return {c.base}::genHashKey({keyTNames + ", " if keyTNames else ""}h);\n'
            else:
                struct += f'    const string& k = {c.name}::genKey({keyTNames});\n'
                struct += f'    h = tku::genHash(h, k);\n'
                struct += f'    return h;\n'
            struct += '}\n\n'

            # getHashKey
            struct += f'r_uint64 {c.name}::getHashKey() const\n'
            struct += '{\n'
            if hasBase and not ownKeyNames:
                struct += f'    return {c.base}::getHashKey();\n'
            else:
                struct += f'    return genHashKey({keyVNames});\n'
            struct += '}\n\n'

            # keyBuffer — 先调基类再处理自身
            struct += f'fmt::memory_buffer& {c.name}::keyBuffer(fmt::memory_buffer& buf) const\n'
            struct += '{\n'
            if hasBase:
                struct += f'    {c.base}::keyBuffer(buf);\n'
            struct += c.keyBuffer()
            struct += f'    return buf;\n'
            struct += '}\n\n'

            # 析构函数
            struct += f'{c.name}::~{c.name}()\n'
            struct += '{\n'
            struct += '\n'
            struct += '}\n\n'
            # 序列化实现
            if 'proto' in c.attribute:
                struct += self.genProtoCpp(c)
            structs.append(struct)

        result = "\n".join(structs)
        return result

    def genClassDef(self):
        result = self.prop.defValues()
        # 输出别名声明
        for _, s in self.prop.structs.items():
            if s.alias:
                result += f'\nusing {s.alias} = {s.name};\nusing {s.alias}Ptr = {s.name}Ptr;\n'
        return result

    def jointHppHeader(self, content):
        includeGuard = f"__TK_{self.prop.nameSpace}_{self.prop.serviceName}_H__".upper()
        result = textwrap.dedent('''\
            /**
             * AUTO-GENERATED FILE
             * --------------------
             * This file was generated automatically by a Python script.
             * DO NOT MODIFY THIS FILE MANUALLY.
             * Any changes will be overwritten the next time the script runs.
             */
            ''')
        result += '\n'
        result += f'#ifndef {includeGuard}'
        result += '\n'
        result += f'#define {includeGuard}'
        result += '\n\n'
        result += content
        result += f'#endif // {includeGuard}'
        return result

    def jointCppHeader(self, content):
        result = textwrap.dedent('''\
            /**
             * AUTO-GENERATED FILE
             * --------------------
             * This file was generated automatically by a Python script.
             * DO NOT MODIFY THIS FILE MANUALLY.
             * Any changes will be overwritten the next time the script runs.
             */
            ''')
        result += '\n'
        result += content
        return result

    def jointDefHeader(self, content):
        includeGuard = f"__TK_{self.prop.nameSpace}_{self.prop.serviceName}_DEF_H__".upper()
        result = textwrap.dedent('''\
            /**
             * AUTO-GENERATED FILE
             * --------------------
             * This file was generated automatically by a Python script.
             * DO NOT MODIFY THIS FILE MANUALLY.
             * Any changes will be overwritten the next time the script runs.
             */
            ''')
        result += '\n'
        result += f'#ifndef {includeGuard}'
        result += '\n'
        result += f'#define {includeGuard}'
        result += '\n\n'
        result += content
        result += f'#endif // {includeGuard}'
        return result

    def saveToFile(self, outputFile, content):
        try:
            if os.path.exists(outputFile):
                with codecs.open(outputFile, 'r', encoding='utf-8-sig') as f:
                    rawData = f.read()
            else:
                rawData = ""
        except Exception:
            rawData = ""

        if rawData != content:
            with codecs.open(outputFile, 'w', encoding='utf-8-sig') as f:
                f.write(content)

    def statusCheck(self, oldStatus, line):
        line = line.lstrip()
        if not isinstance(oldStatus, EStateMachine):
            oldStatus = EStateMachine.NONE
        if oldStatus < EStateMachine.NAMESPACE:
            if line.startswith('Namespace'):
                return EStateMachine.NAMESPACE, False
        if oldStatus < EStateMachine.SERVERNAME:
            if line.startswith('ServiceName'):
                return EStateMachine.SERVERNAME, False
        if oldStatus < EStateMachine.EXPORTMACRO:
            if line.startswith('ExportMacro'):
                return EStateMachine.EXPORTMACRO, False
        if oldStatus < EStateMachine.HPPINCLUDESBEGIN:
            if line.startswith('Includes'):
                return EStateMachine.HPPINCLUDESBEGIN, False
        if oldStatus == EStateMachine.HPPINCLUDESBEGIN:
            if line.startswith(')'):
                return EStateMachine.HPPINCLUDESEND, True
            else:
                return EStateMachine.HPPINCLUDESBEGIN, False
        if oldStatus < EStateMachine.CPPINCLUDESBEGIN:
            if line.startswith('CppIncludes'):
                return EStateMachine.CPPINCLUDESBEGIN, True
        if oldStatus == EStateMachine.CPPINCLUDESBEGIN:
            if line.startswith(')'):
                return EStateMachine.CPPINCLUDESEND, True
            else:
                return EStateMachine.CPPINCLUDESBEGIN, False
        if oldStatus < EStateMachine.DEFINCLUDESBEGIN:
            if line.startswith('DefIncludes'):
                return EStateMachine.DEFINCLUDESBEGIN, True
        if oldStatus == EStateMachine.DEFINCLUDESBEGIN:
            if line.startswith(')'):
                return EStateMachine.DEFINCLUDESEND, True
            else:
                return EStateMachine.DEFINCLUDESBEGIN, False
        if oldStatus < EStateMachine.PROTOINCLUDESBEGIN:
            if line.startswith('ProtoIncludes'):
                return EStateMachine.PROTOINCLUDESBEGIN, True
        if oldStatus == EStateMachine.PROTOINCLUDESBEGIN:
            if line.startswith(')'):
                return EStateMachine.PROTOINCLUDESEND, True
            else:
                return EStateMachine.PROTOINCLUDESBEGIN, False
        if oldStatus < EStateMachine.STRUCTSBEGIN or oldStatus == EStateMachine.STRUCTSEND:
            if line.startswith('class_'):
                return EStateMachine.STRUCTSBEGIN, False
        if oldStatus == EStateMachine.STRUCTSBEGIN:
            if line.startswith('id'):
                return EStateMachine.STRUCTSID, False
        if oldStatus == EStateMachine.STRUCTSID:
            if line.startswith('prop'):
                return EStateMachine.STRUCTSPROP, False
        if oldStatus == EStateMachine.STRUCTSPROP:
            if line.startswith('base:'):
                return EStateMachine.STRUCTSBASE, False
            if line.startswith('alias:'):
                return EStateMachine.STRUCTALIAS, False
            if line.startswith('fields'):
                return EStateMachine.STRUCTSFIELD, True
        if oldStatus == EStateMachine.STRUCTSBASE:
            if line.startswith('alias:'):
                return EStateMachine.STRUCTALIAS, False
            if line.startswith('fields'):
                return EStateMachine.STRUCTSFIELD, True
        if oldStatus == EStateMachine.STRUCTALIAS:
            if line.startswith('fields'):
                return EStateMachine.STRUCTSFIELD, True
        if oldStatus == EStateMachine.STRUCTSFIELD:
            if line.startswith(')'):
                return EStateMachine.STRUCTSEND, True
            else:
                return EStateMachine.STRUCTSFIELD, False
        return oldStatus, False

    def parserNamespace(self, line):
        match = re.match(r'^\s*Namespace\s*=\s*(\S+)', line)
        if match:
            self.prop.nameSpace = match.group(1)

    def parserServerName(self, line):
        match = re.match(r'^\s*ServiceName\s*=\s*(\S+)', line)
        if match:
            self.prop.serviceName = match.group(1)

    def parserExportMacro(self, line):
        match = re.match(r'^\s*ExportMacro\s*=\s*(\S+)', line)
        if match:
            self.prop.exportMacro = match.group(1)

    def parserHppIncludes(self, line):
        match = re.match(r'^([\w/]+\.\w+),?$', line.strip())
        if match:
            self.prop.hppIncludes.append(match.group(1))

    def parserCppIncludes(self, line):
        match = re.match(r'^([\w/]+\.\w+),?$', line.strip())
        if match:
            self.prop.cppIncludes.append(match.group(1))

    def parserDefIncludes(self, line):
        match = re.match(r'^([\w/]+\.\w+),?$', line.strip())
        if match:
            self.prop.defIncludes.append(match.group(1))

    def parserProtoIncludes(self, line):
        match = re.match(r'^([\w/]+\.\w+),?$', line.strip())
        if match:
            self.prop.protoIncludes.append(match.group(1))

    def parserStructName(self, line):
        match = re.match(r"class_(\w+):", line)
        if match:
            self.__currentClass = match.group(1)
            if self.__currentClass not in self.prop.structs:
                self.prop.structs[self.__currentClass] = TKSClass(self.__currentClass)

    def parserStructID(self, line):
        match = re.search(r'id:\s*(\d+)', line)
        if match and self.__currentClass in self.prop.structs:
            self.prop.structs[self.__currentClass].id = int(match.group(1))

    def parserStructProp(self, line):
        match = re.findall(r'prop:\s*([\w]+)|,\s*([\w]+)', line)
        if match and self.__currentClass in self.prop.structs:
            flat = [item for pair in match for item in pair if item]
            self.prop.structs[self.__currentClass].attribute = [x.strip() for x in flat]

    def parserStructBase(self, line):
        match = re.search(r'base:\s*(\w+)', line)
        if match and self.__currentClass in self.prop.structs:
            self.prop.structs[self.__currentClass].base = match.group(1)

    def parserStructAlias(self, line):
        match = re.search(r'alias:\s*(\w+)', line)
        if match and self.__currentClass in self.prop.structs:
            self.prop.structs[self.__currentClass].alias = match.group(1)

    def parserStructField(self, line):
        match = re.match(r'^\s*(\w+)\s*:\s*#(\w+)\s*\|\s*([^;]*);\s*(?:\/\/\s*(.*))?$', line)
        if match and self.__currentClass in self.prop.structs:
            field = TKSField()
            field.vname = match.group(1)
            field.type = match.group(2)
            field.remark = match.group(4)

            parts = match.group(3)
            attrs = {}
            attr_pattern = re.compile(r'(\w+)\s*=\s*([^;|]+?)\s*(?:;|\||$)')
            for key, val in attr_pattern.findall(parts):
                attrs[key] = val

            field.cname = attrs.get("name", '')
            field.isKey = attrs.get("isKey", '') == '1'
            field.fid = int(attrs.get("fid", -1))

            self.prop.structs[self.__currentClass].fields.append(field)

    def parser(self, content):
        try:
            lines = content.splitlines()
            status = EStateMachine.NONE
            for line in lines:
                if line.strip().startswith('#'):
                    continue
                status, skip = self.statusCheck(status, line)
                if skip:
                    continue

                if status == EStateMachine.NAMESPACE:
                    self.parserNamespace(line)
                elif status == EStateMachine.SERVERNAME:
                    self.parserServerName(line)
                elif status == EStateMachine.EXPORTMACRO:
                    self.parserExportMacro(line)
                elif status == EStateMachine.HPPINCLUDESBEGIN:
                    self.parserHppIncludes(line)
                elif status == EStateMachine.CPPINCLUDESBEGIN:
                    self.parserCppIncludes(line)
                elif status == EStateMachine.DEFINCLUDESBEGIN:
                    self.parserDefIncludes(line)
                elif status == EStateMachine.PROTOINCLUDESBEGIN:
                    self.parserProtoIncludes(line)
                elif status == EStateMachine.STRUCTSBEGIN:
                    self.parserStructName(line)
                elif status == EStateMachine.STRUCTSID:
                    self.parserStructID(line)
                elif status == EStateMachine.STRUCTSPROP:
                    self.parserStructProp(line)
                elif status == EStateMachine.STRUCTSBASE:
                    self.parserStructBase(line)
                elif status == EStateMachine.STRUCTALIAS:
                    self.parserStructAlias(line)
                elif status == EStateMachine.STRUCTSFIELD:
                    self.parserStructField(line)
            self.assignFids()
            return True
        except Exception as e:
            print(f'解析异常: {e}')
            traceback.print_exc()
            return False

