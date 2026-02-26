
//**************************************************************
//
// Code generator SKELETON
//
// Read the comments carefully. Make sure to
//    initialize the base class tags in
//       `CgenClassTable::CgenClassTable'
//
//    Add the label for the dispatch tables to
//       `IntEntry::code_def'
//       `StringEntry::code_def'
//       `BoolConst::code_def'
//
//    Add code to emit everyting else that is needed
//       in `CgenClassTable::code'
//
//
// The files as provided will produce code to begin the code
// segments, declare globals, and emit constants.  You must
// fill in the rest.
//
//**************************************************************

#include "cgen.h"
#include "cgen_gc.h"
#include "cool-tree.h"
#include "cool-tree.handcode.h"
#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <ios>
#include <iostream>
#include <iterator>
#include <map>
#include <ostream>
#include <sstream>
#include <stack>
#include <utility>
#include <vector>

extern void emit_string_constant(ostream &str, char *s);
extern int cgen_debug;
CgenClassTable *codegen_classtable = nullptr;
int label_count = 0;

//
// Three symbols from the semantic analyzer (semant.cc) are used.
// If e : No_type, then no code is generated for e.
// Special code is generated for new SELF_TYPE.
// The name "self" also generates code different from other references.
//
//////////////////////////////////////////////////////////////////////
//
// Symbols
//
// For convenience, a large number of symbols are predefined here.
// These symbols include the primitive type and method names, as well
// as fixed names used by the runtime system.
//
//////////////////////////////////////////////////////////////////////
Symbol arg, arg2, Bool, concat, cool_abort, copy, Int, in_int, in_string, IO,
    length, Main, main_meth, No_class, No_type, Object, out_int, out_string,
    prim_slot, self, SELF_TYPE, Str, str_field, substr, type_name, val;
//
// Initializing the predefined symbols.
//
static void initialize_constants(void) {
  arg = idtable.add_string("arg");
  arg2 = idtable.add_string("arg2");
  Bool = idtable.add_string("Bool");
  concat = idtable.add_string("concat");
  cool_abort = idtable.add_string("abort");
  copy = idtable.add_string("copy");
  Int = idtable.add_string("Int");
  in_int = idtable.add_string("in_int");
  in_string = idtable.add_string("in_string");
  IO = idtable.add_string("IO");
  length = idtable.add_string("length");
  Main = idtable.add_string("Main");
  main_meth = idtable.add_string("main");
  //   _no_class is a symbol that can't be the name of any
  //   user-defined class.
  No_class = idtable.add_string("_no_class");
  No_type = idtable.add_string("_no_type");
  Object = idtable.add_string("Object");
  out_int = idtable.add_string("out_int");
  out_string = idtable.add_string("out_string");
  prim_slot = idtable.add_string("_prim_slot");
  self = idtable.add_string("self");
  SELF_TYPE = idtable.add_string("SELF_TYPE");
  Str = idtable.add_string("String");
  str_field = idtable.add_string("_str_field");
  substr = idtable.add_string("substr");
  type_name = idtable.add_string("type_name");
  val = idtable.add_string("_val");
}

static const char *gc_init_names[] = {"_NoGC_Init", "_GenGC_Init",
                                      "_ScnGC_Init"};
static const char *gc_collect_names[] = {"_NoGC_Collect", "_GenGC_Collect",
                                         "_ScnGC_Collect"};

//  BoolConst is a class that implements code generation for operations
//  on the two booleans, which are given global names here.
BoolConst falsebool(FALSE);
BoolConst truebool(TRUE);

//*********************************************************
//
// Define method for code generation
//
// This is the method called by the compiler driver
// `cgtest.cc'. cgen takes an `ostream' to which the assembly will be
// emmitted, and it passes this and the class list of the
// code generator tree to the constructor for `CgenClassTable'.
// That constructor performs all of the work of the code
// generator.
//
//*********************************************************

void program_class::cgen(ostream &os) {
  // spim wants comments to start with '#'
  os << "# start of generated code\n";

  initialize_constants();
  codegen_classtable = new CgenClassTable(classes, os);
  codegen_classtable->code();
  codegen_classtable->exitscope();

  os << "\n# end of generated code\n";
}

//////////////////////////////////////////////////////////////////////////////
//
//  emit_* procedures
//
//  emit_X  writes code for operation "X" to the output stream.
//  There is an emit_X for each opcode X, as well as emit_ functions
//  for generating names according to the naming conventions (see emit.h)
//  and calls to support functions defined in the trap handler.
//
//  Register names and addresses are passed as strings.  See `emit.h'
//  for symbolic names you can use to refer to the strings.
//
//////////////////////////////////////////////////////////////////////////////

static void emit_load(const char *dest_reg, int offset, const char *source_reg,
                      ostream &s) {
  s << LW << dest_reg << " " << offset * WORD_SIZE << "(" << source_reg << ")"
    << endl;
}

static void emit_store(const char *source_reg, int offset, const char *dest_reg,
                       ostream &s) {
  s << SW << source_reg << " " << offset * WORD_SIZE << "(" << dest_reg << ")"
    << endl;
}

static void emit_load_imm(const char *dest_reg, int val, ostream &s) {
  s << LI << dest_reg << " " << val << endl;
}

static void emit_load_address(const char *dest_reg, const char *address,
                              ostream &s) {
  s << LA << dest_reg << " " << address << endl;
}

static void emit_partial_load_address(const char *dest_reg, ostream &s) {
  s << LA << dest_reg << " ";
}

static void emit_load_bool(const char *dest, const BoolConst &b, ostream &s) {
  emit_partial_load_address(dest, s);
  b.code_ref(s);
  s << endl;
}

static void emit_load_string(const char *dest, StringEntry *str, ostream &s) {
  emit_partial_load_address(dest, s);
  str->code_ref(s);
  s << endl;
}

static void emit_load_int(const char *dest, IntEntry *i, ostream &s) {
  emit_partial_load_address(dest, s);
  i->code_ref(s);
  s << endl;
}

static void emit_move(const char *dest_reg, const char *source_reg,
                      ostream &s) {
  s << MOVE << dest_reg << " " << source_reg << endl;
}

static void emit_neg(const char *dest, const char *src1, ostream &s) {
  s << NEG << dest << " " << src1 << endl;
}

static void emit_add(const char *dest, const char *src1, const char *src2,
                     ostream &s) {
  s << ADD << dest << " " << src1 << " " << src2 << endl;
}

static void emit_addu(const char *dest, const char *src1, const char *src2,
                      ostream &s) {
  s << ADDU << dest << " " << src1 << " " << src2 << endl;
}

static void emit_addiu(const char *dest, const char *src1, int imm,
                       ostream &s) {
  s << ADDIU << dest << " " << src1 << " " << imm << endl;
}

static void emit_div(const char *dest, const char *src1, const char *src2,
                     ostream &s) {
  s << DIV << dest << " " << src1 << " " << src2 << endl;
}

static void emit_mul(const char *dest, const char *src1, const char *src2,
                     ostream &s) {
  s << MUL << dest << " " << src1 << " " << src2 << endl;
}

static void emit_sub(const char *dest, const char *src1, const char *src2,
                     ostream &s) {
  s << SUB << dest << " " << src1 << " " << src2 << endl;
}

static void emit_sll(const char *dest, const char *src1, int num, ostream &s) {
  s << SLL << dest << " " << src1 << " " << num << endl;
}

static void emit_jalr(const char *dest, ostream &s) {
  s << JALR << "\t" << dest << endl;
}

static void emit_jal(const char *address, ostream &s) {
  s << JAL << address << endl;
}

static void emit_return(ostream &s) { s << RET << endl; }

static void emit_gc_assign(ostream &s) { s << JAL << "_GenGC_Assign" << endl; }

static void emit_disptable_ref(Symbol sym, ostream &s) {
  s << sym << DISPTAB_SUFFIX;
}

static void emit_disptable_def(Symbol sym, ostream &s) {
  emit_disptable_ref(sym, s);
  s << LABEL;
}

static void emit_init_ref(Symbol sym, ostream &s) {
  s << sym << CLASSINIT_SUFFIX;
}

static void emit_init_def(Symbol sym, ostream &s) {
  emit_init_ref(sym, s);
  s << LABEL;
}

static void emit_label_ref(int l, ostream &s) { s << "label" << l; }

static void emit_protobj_ref(Symbol sym, ostream &s) {
  s << sym << PROTOBJ_SUFFIX;
}

static void emit_protobj_def(Symbol sym, ostream &s) {
  emit_protobj_ref(sym, s);
  s << LABEL;
}

static void emit_method_ref(Symbol classname, Symbol methodname, ostream &s) {
  s << classname << METHOD_SEP << methodname;
}

static void emit_method_def(Symbol classname, Symbol methodname, ostream &s) {
  emit_method_ref(classname, methodname, s);
  s << LABEL;
}

static void emit_label_def(int l, ostream &s) {
  emit_label_ref(l, s);
  s << LABEL;
}

static void emit_beqz(const char *source, int label, ostream &s) {
  s << BEQZ << source << " ";
  emit_label_ref(label, s);
  s << endl;
}

static void emit_beq(const char *src1, const char *src2, int label,
                     ostream &s) {
  s << BEQ << src1 << " " << src2 << " ";
  emit_label_ref(label, s);
  s << endl;
}

static void emit_bne(const char *src1, const char *src2, int label,
                     ostream &s) {
  s << BNE << src1 << " " << src2 << " ";
  emit_label_ref(label, s);
  s << endl;
}

static void emit_bleq(const char *src1, const char *src2, int label,
                      ostream &s) {
  s << BLEQ << src1 << " " << src2 << " ";
  emit_label_ref(label, s);
  s << endl;
}

static void emit_blt(const char *src1, const char *src2, int label,
                     ostream &s) {
  s << BLT << src1 << " " << src2 << " ";
  emit_label_ref(label, s);
  s << endl;
}

static void emit_blti(const char *src1, int imm, int label, ostream &s) {
  s << BLT << src1 << " " << imm << " ";
  emit_label_ref(label, s);
  s << endl;
}

static void emit_bgti(const char *src1, int imm, int label, ostream &s) {
  s << BGT << src1 << " " << imm << " ";
  emit_label_ref(label, s);
  s << endl;
}

static void emit_branch(int l, ostream &s) {
  s << BRANCH;
  emit_label_ref(l, s);
  s << endl;
}

//
// Push a register on the stack. The stack grows towards smaller addresses.
//
static void emit_push(const char *reg, ostream &str) {
  emit_store(reg, 0, SP, str);
  emit_addiu(SP, SP, -4, str);
}

//
// Fetch the integer value in an Int object.
// Emits code to fetch the integer value of the Integer object pointed
// to by register source into the register dest
//
static void emit_fetch_int(const char *dest, const char *source, ostream &s) {
  emit_load(dest, DEFAULT_OBJFIELDS, source, s);
}

//
// Emits code to store the integer value contained in register source
// into the Integer object pointed to by dest.
//
static void emit_store_int(const char *source, const char *dest, ostream &s) {
  emit_store(source, DEFAULT_OBJFIELDS, dest, s);
}

static void emit_test_collector(ostream &s) {
  emit_push(ACC, s);
  emit_move(ACC, SP, s);  // stack end
  emit_move(A1, ZERO, s); // allocate nothing
  s << JAL << gc_collect_names[cgen_Memmgr] << endl;
  emit_addiu(SP, SP, 4, s);
  emit_load(ACC, 0, SP, s);
}

static void emit_gc_check(const char *source, ostream &s) {
  if (strcmp(source, A1))
    emit_move(A1, source, s);
  s << JAL << "_gc_check" << endl;
}

///////////////////////////////////////////////////////////////////////////////
//
// coding strings, ints, and booleans
//
// Cool has three kinds of constants: strings, ints, and booleans.
// This section defines code generation for each type.
//
// All string constants are listed in the global "stringtable" and have
// type StringEntry.  StringEntry methods are defined both for String
// constant definitions and references.
//
// All integer constants are listed in the global "inttable" and have
// type IntEntry.  IntEntry methods are defined for Int
// constant definitions and references.
//
// Since there are only two Bool values, there is no need for a table.
// The two booleans are represented by instances of the class BoolConst,
// which defines the definition and reference methods for Bools.
//
///////////////////////////////////////////////////////////////////////////////

//
// Strings
//
void StringEntry::code_ref(ostream &s) { s << STRCONST_PREFIX << index; }

//
// Emit code for a constant String.
// You should fill in the code naming the dispatch table.
//

void StringEntry::code_def(ostream &s, int stringclasstag) {
  IntEntryP lensym = inttable.add_int(len);

  // Add -1 eye catcher
  s << WORD << "-1" << endl;

  code_ref(s);
  s << LABEL                          // label
    << WORD << stringclasstag << endl // tag
    << WORD << (DEFAULT_OBJFIELDS + STRING_SLOTS + (len + 4) / 4)
    << endl // size
    << WORD;

  /***** Add dispatch information for class String ******/
  s << 4;

  s << endl; // dispatch table
  s << WORD;
  lensym->code_ref(s);
  s << endl;                    // string length
  emit_string_constant(s, str); // ascii string
  s << ALIGN;                   // align to word
}

//
// StrTable::code_string
// Generate a string object definition for every string constant in the
// stringtable.
//
void StrTable::code_string_table(ostream &s, int stringclasstag) {
  for (List<StringEntry> *l = tbl; l; l = l->tl())
    l->hd()->code_def(s, stringclasstag);
}

//
// Ints
//
void IntEntry::code_ref(ostream &s) { s << INTCONST_PREFIX << index; }

//
// Emit code for a constant Integer.
// You should fill in the code naming the dispatch table.
//

void IntEntry::code_def(ostream &s, int intclasstag) {
  // Add -1 eye catcher
  s << WORD << "-1" << endl;

  code_ref(s);
  s << LABEL                                           // label
    << WORD << intclasstag << endl                     // class tag
    << WORD << (DEFAULT_OBJFIELDS + INT_SLOTS) << endl // object size
    << WORD;

  /***** Add dispatch information for class Int ******/
  s << 2;

  s << endl;                // dispatch table
  s << WORD << str << endl; // integer value
}

//
// IntTable::code_string_table
// Generate an Int object definition for every Int constant in the
// inttable.
//
void IntTable::code_string_table(ostream &s, int intclasstag) {
  for (List<IntEntry> *l = tbl; l; l = l->tl())
    l->hd()->code_def(s, intclasstag);
}

//
// Bools
//
BoolConst::BoolConst(int i) : val(i) { assert(i == 0 || i == 1); }

void BoolConst::code_ref(ostream &s) const { s << BOOLCONST_PREFIX << val; }

//
// Emit code for a constant Bool.
// You should fill in the code naming the dispatch table.
//

void BoolConst::code_def(ostream &s, int boolclasstag) {
  // Add -1 eye catcher
  s << WORD << "-1" << endl;

  code_ref(s);
  s << LABEL                                            // label
    << WORD << boolclasstag << endl                     // class tag
    << WORD << (DEFAULT_OBJFIELDS + BOOL_SLOTS) << endl // object size
    << WORD;

  /***** Add dispatch information for class Bool ******/
  s << 3;

  s << endl;                // dispatch table
  s << WORD << val << endl; // value (0 or 1)
}

//////////////////////////////////////////////////////////////////////////////
//
//  CgenClassTable methods
//
//////////////////////////////////////////////////////////////////////////////

//***************************************************
//
//  Emit code to start the .data segment and to
//  declare the global names.
//
//***************************************************

void CgenClassTable::code_global_data() {
  Symbol main = idtable.lookup_string(MAINNAME);
  Symbol string = idtable.lookup_string(STRINGNAME);
  Symbol integer = idtable.lookup_string(INTNAME);
  Symbol boolc = idtable.lookup_string(BOOLNAME);

  str << "\t.data\n" << ALIGN;
  //
  // The following global names must be defined first.
  //
  str << GLOBAL << CLASSNAMETAB << endl;
  str << GLOBAL;
  emit_protobj_ref(main, str);
  str << endl;
  str << GLOBAL;
  emit_protobj_ref(integer, str);
  str << endl;
  str << GLOBAL;
  emit_protobj_ref(string, str);
  str << endl;
  str << GLOBAL;
  falsebool.code_ref(str);
  str << endl;
  str << GLOBAL;
  truebool.code_ref(str);
  str << endl;
  str << GLOBAL << INTTAG << endl;
  str << GLOBAL << BOOLTAG << endl;
  str << GLOBAL << STRINGTAG << endl;

  //
  // We also need to know the tag of the Int, String, and Bool classes
  // during code generation.
  //
  str << INTTAG << LABEL << WORD << intclasstag << endl;
  str << BOOLTAG << LABEL << WORD << boolclasstag << endl;
  str << STRINGTAG << LABEL << WORD << stringclasstag << endl;
}

//***************************************************
//
//  Emit code to start the .text segment and to
//  declare the global names.
//
//***************************************************

void CgenClassTable::code_global_text() {
  str << GLOBAL << HEAP_START << endl
      << HEAP_START << LABEL << WORD << 0 << endl
      << "\t.text" << endl
      << GLOBAL;
  emit_init_ref(idtable.add_string("Main"), str);
  str << endl << GLOBAL;
  emit_init_ref(idtable.add_string("Int"), str);
  str << endl << GLOBAL;
  emit_init_ref(idtable.add_string("String"), str);
  str << endl << GLOBAL;
  emit_init_ref(idtable.add_string("Bool"), str);
  str << endl << GLOBAL;
  emit_method_ref(idtable.add_string("Main"), idtable.add_string("main"), str);
  str << endl;
}

void CgenClassTable::code_bools(int boolclasstag) {
  falsebool.code_def(str, boolclasstag);
  truebool.code_def(str, boolclasstag);
}

void CgenClassTable::code_select_gc() {
  //
  // Generate GC choice constants (pointers to GC functions)
  //
  str << GLOBAL << "_MemMgr_INITIALIZER" << endl;
  str << "_MemMgr_INITIALIZER:" << endl;
  str << WORD << gc_init_names[cgen_Memmgr] << endl;
  str << GLOBAL << "_MemMgr_COLLECTOR" << endl;
  str << "_MemMgr_COLLECTOR:" << endl;
  str << WORD << gc_collect_names[cgen_Memmgr] << endl;
  str << GLOBAL << "_MemMgr_TEST" << endl;
  str << "_MemMgr_TEST:" << endl;
  str << WORD << (cgen_Memmgr_Test == GC_TEST) << endl;
}

//********************************************************
//
// Emit code to reserve space for and initialize all of
// the constants.  Class names should have been added to
// the string table (in the supplied code, is is done
// during the construction of the inheritance graph), and
// code for emitting string constants as a side effect adds
// the string's length to the integer table.  The constants
// are emmitted by running through the stringtable and inttable
// and producing code for each entry.
//
//********************************************************

void CgenClassTable::code_initializer(CgenNodeP nd) {
  Symbol name = nd->get_name();
  emit_init_def(name, str);

  emit_addiu(SP, SP, -12, str);
  emit_store(FP, 3, SP, str);
  emit_store(SELF, 2, SP, str);
  emit_store(RA, 1, SP, str);

  emit_addiu(FP, SP, 4, str);
  emit_move(SELF, ACC, str);

  if (nd->parent != No_class) {
    str << JAL;
    emit_init_ref(nd->parent, str);
    str << endl;
  }

  std::vector<attr_class *> attributes = nd->get_attributes();
  std::map<Symbol, std::pair<Symbol, int>> &attr_entries_table =
      nd->get_attr_entries_table();
  for (attr_class *attribute : attributes) {
    int index = attr_entries_table[attribute->name].second;

    std::stringstream stream;
    attribute->init->dump(stream, 0);
    std::string string = stream.str();

    if (string == "no_expr\n") {
      attr_entries_table[attribute->name].first = attribute->type_decl;
      if (attribute->type_decl == Int) {
        emit_load_int(ACC, inttable.lookup_string("0"), str);
        emit_store(ACC, 3 + index, SELF, str);
      } else if (attribute->type_decl == Str) {
        emit_load_string(ACC, stringtable.lookup_string(""), str);
        emit_store(ACC, 3 + index, SELF, str);
      } else if (attribute->type_decl == Bool) {
        emit_load_bool(ACC, BoolConst(0), str);
        emit_store(ACC, 3 + index, SELF, str);
      }
    } else {
      Environment env;
      env.current_class = nd;
      attribute->init->code(str, env);

      attr_entries_table[attribute->name].first = attribute->init->type;

      emit_store(ACC, 3 + index, SELF, str);
      if (cgen_Memmgr == 1) {
        emit_addiu(A1, SELF, 4 * (3 + index), str);
        emit_gc_assign(str);
      }
    }
  }

  emit_move(ACC, SELF, str);

  emit_load(FP, 3, SP, str);
  emit_load(SELF, 2, SP, str);
  emit_load(RA, 1, SP, str);
  emit_addiu(SP, SP, 12, str);

  emit_return(str);
}

void CgenClassTable::code_initializers() {
  for (List<CgenNode> *l = nds; l; l = l->tl())
    code_initializer(l->hd());
}

void CgenClassTable::code_constants() {
  //
  // Add constants that are required by the code generator.
  //
  stringtable.add_string("");
  inttable.add_string("0");

  stringtable.code_string_table(str, stringclasstag);
  inttable.code_string_table(str, intclasstag);
  code_bools(boolclasstag);
}

void CgenClassTable::code_class_name_table() {
  str << CLASSNAMETAB << LABEL;

  std::stack<CgenNodeP> stack;

  for (List<CgenNode> *l = nds; l; l = l->tl()) {
    stack.push(l->hd());
  }

  while (!stack.empty()) {
    CgenNodeP node = stack.top();
    stack.pop();
    StringEntry *str_entry =
        stringtable.lookup_string(node->name->get_string());

    str << WORD;
    str_entry->code_ref(str);
    str << endl;
  }
}

void CgenClassTable::code_class_object_table() {
  str << CLASSOBJTAB << LABEL;

  std::stack<CgenNodeP> stack;

  for (List<CgenNode> *l = nds; l; l = l->tl()) {
    stack.push(l->hd());
  }

  while (!stack.empty()) {
    CgenNodeP node = stack.top();
    stack.pop();
    StringEntry *str_entry =
        stringtable.lookup_string(node->name->get_string());

    str << WORD;
    emit_protobj_ref(str_entry, str);
    str << endl << WORD;
    emit_init_ref(str_entry, str);
    str << endl;
  }
}

void CgenClassTable::code_dispatch_table(CgenNodeP nd) {
  Symbol name = nd->get_name();
  emit_disptable_def(name, str);
  for (method_class *method : nd->get_methods()) {
    str << WORD;
    Symbol classname = nd->get_dispatch_methods_table()[method->name];
    emit_method_ref(classname, method->name, str);
    str << endl;
  }
}

void CgenClassTable::code_dispatch_tables() {
  for (List<CgenNode> *l = nds; l; l = l->tl()) {
    code_dispatch_table(l->hd());
  }
}

void CgenClassTable::code_protobject(CgenNodeP nd) {
  Symbol name = nd->get_name();
  emit_protobj_def(name, str);
  int class_tag = get_class_tag(nd);
  int num_attrs = get_numof_attrs(nd);

  str << WORD << class_tag << endl;
  str << WORD << DEFAULT_OBJFIELDS + num_attrs << endl;
  str << WORD << name << DISPTAB_SUFFIX << endl;

  std::vector<attr_class *> attributes = nd->get_attributes();
  for (attr_class *attribute : attributes) {
    if (attribute->name == val) {
      if (nd->name == Int) {
        str << WORD;
        inttable.lookup_string("0")->code_ref(str);
        str << endl;
      } else {
        str << WORD;
        BoolConst(0).code_ref(str);
        str << endl;
      }
    } else if (attribute->name == str_field) {
      str << WORD;
      stringtable.lookup_string("")->code_ref(str);
      str << endl;
    } else {
      if (attribute->type_decl == Int) {
        str << WORD;
        inttable.lookup_string("0")->code_ref(str);
        str << endl;
      } else if (attribute->type_decl == Bool) {
        str << WORD;
        BoolConst(0).code_ref(str);
        str << endl;
      } else if (attribute->type_decl == Str) {
        str << WORD;
        stringtable.lookup_string("")->code_ref(str);
        str << endl;
      } else {
        str << WORD << 0 << endl;
      }
    }
  }
}

void CgenClassTable::code_protobjects() {
  for (List<CgenNode> *l = nds; l; l = l->tl()) {
    code_protobject(l->hd());
  }
}

void CgenClassTable::code_method(CgenNodeP nd, method_class *m) {
  Symbol class_name = nd->get_name();
  Symbol method_name = m->name;
  emit_method_def(class_name, method_name, str);

  emit_addiu(SP, SP, -12, str);
  emit_store(FP, 3, SP, str);
  emit_store(SELF, 2, SP, str);
  emit_store(RA, 1, SP, str);

  emit_addiu(FP, SP, 4, str);
  emit_move(SELF, ACC, str);

  Environment env;
  env.current_class = nd;
  int count = 0;
  for (int i = m->formals->first(); m->formals->more(i);
       i = m->formals->next(i)) {
    ++count;
    env.add_parameter(m->formals->nth(i)->get_name());
  }

  m->expr->code(str, env);

  nd->get_dispatch_entries_table()[m->name].first = m->expr->type;

  emit_load(FP, 3, SP, str);
  emit_load(SELF, 2, SP, str);
  emit_load(RA, 1, SP, str);
  emit_addiu(SP, SP, 12, str);

  emit_addiu(SP, SP, count * 4, str);

  emit_return(str);
}

void CgenClassTable::code_class_methods(CgenNodeP nd) {
  std::vector<method_class *> methods = nd->get_methods();
  std::map<Symbol, Symbol> dispatch_methods_table =
      nd->get_dispatch_methods_table();

  for (method_class *method : methods) {
    if (dispatch_methods_table[method->name] == nd->name)
      code_method(nd, method);
  }
}

void CgenClassTable::code_all_methods() {
  for (List<CgenNode> *l = nds; l; l = l->tl()) {
    CgenNodeP nd = l->hd();
    if (!nd->basic())
      code_class_methods(nd);
  }
}

int CgenClassTable::get_class_tag(CgenNodeP nd) {
  std::stack<CgenNodeP> stack;
  for (List<CgenNode> *l = nds; l; l = l->tl())
    stack.push(l->hd());
  int i = 0;
  while (!stack.empty()) {
    if (nd == stack.top())
      return i;
    stack.pop();
    ++i;
  }
  return -1;
}

int CgenClassTable::get_numof_attrs(CgenNodeP nd) {
  int result = 0;
  if (nd->get_parentnd()->get_name() != No_class) {
    result = get_numof_attrs(nd->get_parentnd());
  }
  Features fs = nd->features;
  for (int i = fs->first(); fs->more(i); i = fs->next(i)) {
    Feature f = fs->nth(i);
    if (attr_class *a = dynamic_cast<attr_class *>(f)) {
      ++result;
    }
  }
  return result;
}

CgenClassTable::CgenClassTable(Classes classes, ostream &s)
    : nds(NULL), str(s) {
  stringclasstag = 4 /* Change to your String class tag here */;
  intclasstag = 2 /* Change to your Int class tag here */;
  boolclasstag = 3 /* Change to your Bool class tag here */;

  enterscope();
  if (cgen_debug)
    cout << "Building CgenClassTable" << endl;
  install_basic_classes();
  install_classes(classes);
  build_inheritance_tree();
}

void CgenClassTable::install_basic_classes() {

  // The tree package uses these globals to annotate the classes built below.
  // curr_lineno  = 0;
  Symbol filename = stringtable.add_string("<basic class>");

  //
  // A few special class names are installed in the lookup table but not
  // the class list.  Thus, these classes exist, but are not part of the
  // inheritance hierarchy.
  // No_class serves as the parent of Object and the other special classes.
  // SELF_TYPE is the self class; it cannot be redefined or inherited.
  // prim_slot is a class known to the code generator.
  //
  addid(No_class,
        new CgenNode(class_(No_class, No_class, nil_Features(), filename),
                     Basic, this));
  addid(SELF_TYPE,
        new CgenNode(class_(SELF_TYPE, No_class, nil_Features(), filename),
                     Basic, this));
  addid(prim_slot,
        new CgenNode(class_(prim_slot, No_class, nil_Features(), filename),
                     Basic, this));

  //
  // The Object class has no parent class. Its methods are
  //        cool_abort() : Object    aborts the program
  //        type_name() : Str        returns a string representation of class
  //        name copy() : SELF_TYPE       returns a copy of the object
  //
  // There is no need for method bodies in the basic classes---these
  // are already built in to the runtime system.
  //
  install_class(new CgenNode(
      class_(
          Object, No_class,
          append_Features(
              append_Features(single_Features(method(cool_abort, nil_Formals(),
                                                     Object, no_expr())),
                              single_Features(method(type_name, nil_Formals(),
                                                     Str, no_expr()))),
              single_Features(
                  method(copy, nil_Formals(), SELF_TYPE, no_expr()))),
          filename),
      Basic, this));

  //
  // The IO class inherits from Object. Its methods are
  //        out_string(Str) : SELF_TYPE          writes a string to the output
  //        out_int(Int) : SELF_TYPE               "    an int    "  "     "
  //        in_string() : Str                    reads a string from the input
  //        in_int() : Int                         "   an int     "  "     "
  //
  install_class(new CgenNode(
      class_(
          IO, Object,
          append_Features(
              append_Features(
                  append_Features(
                      single_Features(method(out_string,
                                             single_Formals(formal(arg, Str)),
                                             SELF_TYPE, no_expr())),
                      single_Features(method(out_int,
                                             single_Formals(formal(arg, Int)),
                                             SELF_TYPE, no_expr()))),
                  single_Features(
                      method(in_string, nil_Formals(), Str, no_expr()))),
              single_Features(method(in_int, nil_Formals(), Int, no_expr()))),
          filename),
      Basic, this));

  //
  // The Int class has no methods and only a single attribute, the
  // "val" for the integer.
  //
  install_class(new CgenNode(
      class_(Int, Object, single_Features(attr(val, prim_slot, no_expr())),
             filename),
      Basic, this));

  //
  // Bool also has only the "val" slot.
  //
  install_class(new CgenNode(
      class_(Bool, Object, single_Features(attr(val, prim_slot, no_expr())),
             filename),
      Basic, this));

  //
  // The class Str has a number of slots and operations:
  //       val                                  ???
  //       str_field                            the string itself
  //       length() : Int                       length of the string
  //       concat(arg: Str) : Str               string concatenation
  //       substr(arg: Int, arg2: Int): Str     substring
  //
  install_class(new CgenNode(
      class_(Str, Object,
             append_Features(
                 append_Features(
                     append_Features(
                         append_Features(
                             single_Features(attr(val, Int, no_expr())),
                             single_Features(
                                 attr(str_field, prim_slot, no_expr()))),
                         single_Features(
                             method(length, nil_Formals(), Int, no_expr()))),
                     single_Features(method(concat,
                                            single_Formals(formal(arg, Str)),
                                            Str, no_expr()))),
                 single_Features(
                     method(substr,
                            append_Formals(single_Formals(formal(arg, Int)),
                                           single_Formals(formal(arg2, Int))),
                            Str, no_expr()))),
             filename),
      Basic, this));
}

// CgenClassTable::install_class
// CgenClassTable::install_classes
//
// install_classes enters a list of classes in the symbol table.
//
void CgenClassTable::install_class(CgenNodeP nd) {
  Symbol name = nd->get_name();

  if (probe(name)) {
    return;
  }

  // The class name is legal, so add it to the list of classes
  // and the symbol table.
  nds = new List<CgenNode>(nd, nds);
  addid(name, nd);
}

void CgenClassTable::install_classes(Classes cs) {
  for (int i = cs->first(); cs->more(i); i = cs->next(i))
    install_class(new CgenNode(cs->nth(i), NotBasic, this));
}

//
// CgenClassTable::build_inheritance_tree
//
void CgenClassTable::build_inheritance_tree() {
  for (List<CgenNode> *l = nds; l; l = l->tl())
    set_relations(l->hd());
}

//
// CgenClassTable::set_relations
//
// Takes a CgenNode and locates its, and its parent's, inheritance nodes
// via the class table.  Parent and child pointers are added as appropriate.
//
void CgenClassTable::set_relations(CgenNodeP nd) {
  CgenNode *parent_node = probe(nd->get_parent());
  nd->set_parentnd(parent_node);
  parent_node->add_child(nd);
}

void CgenNode::add_child(CgenNodeP n) {
  children = new List<CgenNode>(n, children);
}

void CgenNode::set_parentnd(CgenNodeP p) {
  assert(parentnd == NULL);
  assert(p != NULL);
  parentnd = p;
}

std::vector<CgenNodeP> CgenNode::get_parents() {
  std::vector<CgenNodeP> result;
  CgenNodeP class_node = this;

  while (class_node->name != No_class) {
    result.push_back(class_node);
    class_node = class_node->parentnd;
  }

  std::reverse(result.begin(), result.end());

  return result;
}

std::vector<method_class *> &CgenNode::get_methods() {
  if (methods.empty()) {
    std::vector<CgenNodeP> parents = get_parents();

    for (CgenNodeP parent : parents) {
      for (int i = parent->features->first(); parent->features->more(i);
           i = parent->features->next(i)) {
        Feature feature = parent->features->nth(i);
        if (method_class *method = dynamic_cast<method_class *>(feature)) {
          if (dispatch_entries_table.find(method->name) ==
              dispatch_entries_table.end()) {
            methods.push_back(method);

            std::stringstream stream;
            method->expr->dump_type(stream, 0);
            std::string t = stream.str();

            dispatch_entries_table[method->name] = std::make_pair(
                t == ": _no_type\n" ? method->return_type : method->expr->type,
                methods.size() - 1);
            dispatch_methods_table[method->name] = parent->name;
          } else {
            int index = dispatch_entries_table[method->name].second;
            methods[index] = method;
            dispatch_methods_table[method->name] = parent->name;
          }
        }
      }
    }
  }

  return methods;
}

std::map<Symbol, Symbol> &CgenNode::get_dispatch_methods_table() {
  get_methods();
  return dispatch_methods_table;
}

std::map<Symbol, std::pair<Symbol, int>> &
CgenNode::get_dispatch_entries_table() {
  get_methods();
  return dispatch_entries_table;
}

std::map<Symbol, std::pair<Symbol, int>> &CgenNode::get_attr_entries_table() {
  get_attributes();
  return attr_entries_table;
}

std::vector<attr_class *> &CgenNode::get_attributes() {
  if (attributes.empty()) {
    std::vector<CgenNodeP> parents = get_parents();

    for (CgenNodeP parent : parents) {
      for (int i = parent->features->first(); parent->features->more(i);
           i = parent->features->next(i)) {
        Feature feature = parent->features->nth(i);
        if (attr_class *attribute = dynamic_cast<attr_class *>(feature)) {
          attributes.push_back(attribute);
          attr_entries_table[attribute->name] =
              std::make_pair(attribute->type_decl, attributes.size() - 1);
        }
      }
    }
  }

  return attributes;
}

void CgenClassTable::code() {
  if (cgen_debug)
    cout << "coding global data" << endl;
  code_global_data();

  if (cgen_debug)
    cout << "choosing gc" << endl;
  code_select_gc();

  if (cgen_debug)
    cout << "coding constants" << endl;
  code_constants();

  if (cgen_debug)
    cout << "coding class name table" << endl;
  code_class_name_table();

  if (cgen_debug)
    cout << "coding class object table" << endl;
  code_class_object_table();

  if (cgen_debug)
    cout << "coding dispatch tables" << endl;
  code_dispatch_tables();

  if (cgen_debug)
    cout << "coding proto objects" << endl;
  code_protobjects();

  //                 Add your code to emit
  //                   - prototype objects
  //                   - class_nameTab
  //                   - dispatch tables
  //

  if (cgen_debug)
    cout << "coding global text" << endl;
  code_global_text();

  if (cgen_debug)
    cout << "coding initializers" << endl;
  code_initializers();

  if (cgen_debug)
    cout << "coding all methods" << endl;
  code_all_methods();

  //                 Add your code to emit
  //                   - object initializer
  //                   - the class methods
  //                   - etc...
}

CgenNodeP CgenClassTable::root() { return probe(Object); }

///////////////////////////////////////////////////////////////////////
//
// CgenNode methods
//
///////////////////////////////////////////////////////////////////////

CgenNode::CgenNode(Class_ nd, Basicness bstatus, CgenClassTableP ct)
    : class__class((const class__class &)*nd), parentnd(NULL), children(NULL),
      basic_status(bstatus) {
  stringtable.add_string(name->get_string()); // Add class name to string table
}

CgenNodeP CgenClassTable::get_node(Symbol symbol) {
  for (List<CgenNode> *l = nodes(); l; l = l->tl()) {
    if (l->hd()->get_name() == symbol) {
      return l->hd();
    }
  }

  return nullptr;
}

//******************************************************************
//
//   Fill in the following methods to produce code for the
//   appropriate expression.  You may add or remove parameters
//   as you wish, but if you do, remember to change the parameters
//   of the declarations in `cool-tree.h'  Sample code for
//   constant integers, strings, and booleans are provided.
//
//*****************************************************************

void assign_class::code(ostream &s, Environment env) {
  expr->code(s, env);

  std::map<Symbol, std::pair<Symbol, int>> &attr_entries_table =
      env.current_class->get_attr_entries_table();
  int index;

  if ((index = env.lookup_variable(name)) != -1) {
    env.lookup_variable_type(name) = expr->get_type();
    emit_store(ACC, 1 + index, SP, s);
    if (cgen_Memmgr == 1) {
      emit_addiu(A1, SP, 4 * (1 + index), s);
      emit_gc_assign(s);
    }
  } else if ((index = env.lookup_parameter(name)) != -1) {
    emit_store(ACC, 3 + index, FP, s);
    if (cgen_Memmgr == 1) {
      emit_addiu(A1, FP, 4 * (3 + index), s);
      emit_gc_assign(s);
    }
  } else if (attr_entries_table.find(name) != attr_entries_table.end()) {
    attr_entries_table[name].first = expr->type;
    index = attr_entries_table[name].second;
    emit_store(ACC, 3 + index, SELF, s);
    if (cgen_Memmgr == 1) {
      emit_addiu(A1, SELF, 4 * (3 + index), s);
      emit_gc_assign(s);
    }
  }
}

void static_dispatch_class::code(ostream &s, Environment env) {
  for (int i = actual->first(); actual->more(i); i = actual->next(i)) {
    actual->nth(i)->code(s, env);
    env.add_variable(No_class, No_type);
    emit_push(ACC, s);
  }

  expr->code(s, env);

  Symbol classname = type_name;

  std::string addr = classname->get_string();
  addr += DISPTAB_SUFFIX;

  CgenNodeP node = nullptr;
  for (List<CgenNode> *l = codegen_classtable->nodes(); l; l = l->tl()) {
    if (l->hd()->name == classname) {
      node = l->hd();
      break;
    }
  }

  emit_bne(ACC, ZERO, label_count, s);
  emit_load_address(ACC, " str_const0", s);
  emit_load_imm(T1, 1, s);
  emit_jal("_dispatch_abort", s);
  emit_label_def(label_count++, s);

  emit_load_address(T1, addr.c_str(), s);

  Symbol entry_type = node->get_dispatch_entries_table()[name].first;
  if (entry_type == SELF_TYPE) {
    entry_type = expr->get_type();
  }
  if(entry_type == SELF_TYPE) {
    entry_type = env.current_class->name;
  }

  set_type(entry_type);
  int index = node->get_dispatch_entries_table()[name].second;
  emit_load(T1, index, T1, s);
  emit_jalr(T1, s);
}

void dispatch_class::code(ostream &s, Environment env) {
  for (int i = actual->first(); actual->more(i); i = actual->next(i)) {
    actual->nth(i)->code(s, env);
    env.add_variable(No_class, No_type);
    emit_push(ACC, s);
  }

  expr->code(s, env);

  Symbol classname = env.current_class->name;
  if (expr->get_type() != SELF_TYPE) {
    classname = expr->get_type();
  }

  std::string addr = classname->get_string();
  addr += DISPTAB_SUFFIX;

  CgenNodeP node = nullptr;
  for (List<CgenNode> *l = codegen_classtable->nodes(); l; l = l->tl()) {
    if (l->hd()->name == classname) {
      node = l->hd();
      break;
    }
  }

  emit_bne(ACC, ZERO, label_count, s);
  emit_load_address(ACC, " str_const0", s);
  emit_load_imm(T1, 1, s);
  emit_jal("_dispatch_abort", s);
  emit_label_def(label_count++, s);

  emit_load_address(T1, addr.c_str(), s);

  Symbol entry_type = node->get_dispatch_entries_table()[name].first;
  if (entry_type == SELF_TYPE) {
    entry_type = expr->get_type();
  }
  if(entry_type == SELF_TYPE) {
    entry_type = env.current_class->name;
  }

  set_type(entry_type);
  int index = node->get_dispatch_entries_table()[name].second;
  emit_load(T1, index, T1, s);
  emit_jalr(T1, s);
}

void cond_class::code(ostream &s, Environment env) {
  pred->code(s, env);

  emit_fetch_int(T1, ACC, s);

  int label_true = label_count++;
  int label_end = label_count++;

  emit_bne(T1, ZERO, label_true, s);
  else_exp->code(s, env);

  emit_branch(label_end, s);
  emit_label_def(label_true, s);

  then_exp->code(s, env);

  emit_label_def(label_end, s);
}

void loop_class::code(ostream &s, Environment env) {
  int label_loop = label_count++;
  int label_end = label_count++;

  emit_label_def(label_loop, s);
  pred->code(s, env);
  emit_fetch_int(T1, ACC, s);

  emit_beq(T1, ZERO, label_end, s);
  body->code(s, env);
  emit_branch(label_loop, s);

  emit_label_def(label_end, s);
  emit_move(ACC, ZERO, s);
}

void get_all_children(List<CgenNode> *l, std::vector<CgenNodeP> &children) {
  if (!l) {
    return;
  }

  while (l) {
    get_all_children(l->hd()->get_children(), children);
    children.push_back(l->hd());
    l = l->tl();
  }
}

std::vector<CgenNodeP> get_all_children(CgenNodeP nd) {
  std::vector<CgenNodeP> children;
  get_all_children(nd->get_children(), children);
  return children;
}

void typcase_class::code(ostream &s, Environment env) {
  expr->code(s, env);

  Symbol type = expr->get_type();
  if (type == SELF_TYPE) {
    type = env.current_class->get_name();
  }

  emit_bne(ACC, ZERO, label_count, s);
  emit_load_address(ACC, " str_const0", s);
  emit_load_imm(T1, 1, s);
  emit_jal("_case_abort2", s);

  emit_label_def(label_count++, s);

  emit_load(T1, 0, ACC, s);

  std::vector<branch_class *> branches;

  for (int i = cases->first(); cases->more(i); i = cases->next(i)) {
    branch_class *branch = dynamic_cast<branch_class *>(cases->nth(i));
    branches.push_back(branch);
  }

  int start = label_count;
  label_count += branches.size() + 1;

  for (List<CgenNode> *l = codegen_classtable->nodes(); l; l = l->tl()) {
    std::vector<branch_class *>::iterator it = std::find_if(
        branches.begin(), branches.end(), [&](const branch_class *branch) {
          return branch->type_decl == l->hd()->get_name();
        });
    if (it != branches.end()) {
      std::vector<CgenNodeP> children = get_all_children(l->hd());
      children.push_back(l->hd());

      for (CgenNodeP child : children) {
        emit_load_imm(T2, codegen_classtable->get_class_tag(child), s);
        emit_beq(T1, T2, start + std::distance(branches.begin(), it), s);
      }
    }
  }

  emit_jal("_case_abort", s);
  emit_branch(start + branches.size(), s);

  for (std::size_t i = 0; i < branches.size(); ++i) {
    emit_label_def(start + i, s);

    env.enter_scope();
    env.add_variable(branches[i]->name, type_name);
    emit_push(ACC, s);

    branches[i]->expr->code(s, env);

    emit_addiu(SP, SP, 4, s);
    emit_branch(start + branches.size(), s);
  }

  emit_label_def(start + branches.size(), s);
}

void block_class::code(ostream &s, Environment env) {
  for (int i = body->first(); body->more(i); i = body->next(i)) {
    body->nth(i)->code(s, env);
  }
}

void let_class::code(ostream &s, Environment env) {
  init->code(s, env);

  std::stringstream stream;
  init->dump(stream, 0);
  std::string string = stream.str();

  if (string == "no_expr\n") {
    if (type_decl == Int) {
      emit_load_int(ACC, inttable.lookup_string("0"), s);
    } else if (type_decl == Str) {
      emit_load_string(ACC, stringtable.lookup_string(""), s);
    } else if (type_decl == Bool) {
      emit_load_bool(ACC, BoolConst(0), s);
    } else {
      emit_load_imm(ACC, 0, s);
    }
  }

  emit_push(ACC, s);

  env.enter_scope();
  env.add_variable(identifier, string == "no_expr\n" ? type_decl : init->type);

  body->code(s, env);

  env.exit_scope();

  emit_addiu(SP, SP, 4, s);
}

void plus_class::code(ostream &s, Environment env) {
  e1->code(s, env);
  env.add_variable(No_class, No_type);
  emit_push(ACC, s);

  e2->code(s, env);
  emit_jal("Object.copy", s);

  emit_addiu(SP, SP, 4, s);
  emit_load(T1, 0, SP, s);
  emit_move(T2, ACC, s);

  emit_load(T1, 3, T1, s);
  emit_load(T2, 3, T2, s);

  emit_add(T3, T1, T2, s);
  emit_store(T3, 3, ACC, s);
}

void sub_class::code(ostream &s, Environment env) {
  e1->code(s, env);
  env.add_variable(No_class, No_type);
  emit_push(ACC, s);

  e2->code(s, env);
  emit_jal("Object.copy", s);

  emit_addiu(SP, SP, 4, s);
  emit_load(T1, 0, SP, s);
  emit_move(T2, ACC, s);

  emit_load(T1, 3, T1, s);
  emit_load(T2, 3, T2, s);

  emit_sub(T3, T1, T2, s);
  emit_store(T3, 3, ACC, s);
}

void mul_class::code(ostream &s, Environment env) {
  e1->code(s, env);
  env.add_variable(No_class, No_type);
  emit_push(ACC, s);

  e2->code(s, env);
  emit_jal("Object.copy", s);

  emit_addiu(SP, SP, 4, s);
  emit_load(T1, 0, SP, s);
  emit_move(T2, ACC, s);

  emit_load(T1, 3, T1, s);
  emit_load(T2, 3, T2, s);

  emit_mul(T3, T1, T2, s);
  emit_store(T3, 3, ACC, s);
}

void divide_class::code(ostream &s, Environment env) {
  e1->code(s, env);
  env.add_variable(No_class, No_type);
  emit_push(ACC, s);

  e2->code(s, env);
  emit_jal("Object.copy", s);

  emit_addiu(SP, SP, 4, s);
  emit_load(T1, 0, SP, s);
  emit_move(T2, ACC, s);

  emit_load(T1, 3, T1, s);
  emit_load(T2, 3, T2, s);

  emit_div(T3, T1, T2, s);
  emit_store(T3, 3, ACC, s);
}

void neg_class::code(ostream &s, Environment env) {
  e1->code(s, env);
  emit_jal("Object.copy", s);

  emit_move(T1, ACC, s);
  emit_load(T1, 3, T1, s);

  emit_sub(T1, ZERO, T1, s);
  emit_store(T1, 3, ACC, s);
}

void lt_class::code(ostream &s, Environment env) {
  e1->code(s, env);
  emit_push(ACC, s);
  env.add_variable(No_class, No_type);

  e2->code(s, env);

  emit_addiu(SP, SP, 4, s);
  emit_load(T1, 0, SP, s);
  emit_move(T2, ACC, s);

  emit_load(T1, 3, T1, s);
  emit_load(T2, 3, T2, s);
  emit_load_bool(ACC, BoolConst(1), s);

  emit_blt(T1, T2, label_count, s);
  emit_load_bool(ACC, BoolConst(0), s);
  emit_label_def(label_count, s);

  ++label_count;
}

void eq_class::code(ostream &s, Environment env) {
  e1->code(s, env);
  emit_push(ACC, s);
  env.add_variable(No_class, No_type);

  e2->code(s, env);

  emit_addiu(SP, SP, 4, s);
  emit_load(T1, 0, SP, s);
  emit_move(T2, ACC, s);

  emit_load_bool(ACC, BoolConst(1), s);
  if (codegen_classtable->get_node(e1->type)->basic() &&
      codegen_classtable->get_node(e2->type)->basic()) {
    emit_load_bool(A1, BoolConst(0), s);
    emit_jal("equality_test", s);
    return;
  }

  emit_beq(T1, T2, label_count, s);
  emit_load_bool(ACC, BoolConst(0), s);
  emit_label_def(label_count, s);

  ++label_count;
}

void leq_class::code(ostream &s, Environment env) {
  e1->code(s, env);
  emit_push(ACC, s);
  env.add_variable(No_class, No_type);

  e2->code(s, env);

  emit_addiu(SP, SP, 4, s);
  emit_load(T1, 0, SP, s);
  emit_move(T2, ACC, s);

  emit_load(T1, 3, T1, s);
  emit_load(T2, 3, T2, s);
  emit_load_bool(ACC, BoolConst(1), s);

  emit_bleq(T1, T2, label_count, s);
  emit_load_bool(ACC, BoolConst(0), s);
  emit_label_def(label_count, s);

  ++label_count;
}

void comp_class::code(ostream &s, Environment env) {
  e1->code(s, env);

  emit_load(T1, 3, ACC, s);
  emit_load_bool(ACC, BoolConst(1), s);

  emit_beq(T1, ZERO, label_count, s);
  emit_load_bool(ACC, BoolConst(0), s);
  emit_label_def(label_count++, s);
}

void int_const_class::code(ostream &s, Environment env) {
  //
  // Need to be sure we have an IntEntry *, not an arbitrary Symbol
  //
  emit_load_int(ACC, inttable.lookup_string(token->get_string()), s);
}

void string_const_class::code(ostream &s, Environment env) {
  emit_load_string(ACC, stringtable.lookup_string(token->get_string()), s);
}

void bool_const_class::code(ostream &s, Environment env) {
  emit_load_bool(ACC, BoolConst(val), s);
}

void new__class::code(ostream &s, Environment env) {
  if (type_name == Int) {
    emit_load_int(ACC, inttable.lookup_string("0"), s);
    return;
  } else if (type_name == Str) {
    emit_load_string(ACC, stringtable.lookup_string(""), s);
    return;
  } else if (type_name == Bool) {
    emit_load_bool(ACC, BoolConst(0), s);
    return;
  }

  Symbol new_class = type_name;
  if (new_class == SELF_TYPE) {
    new_class = env.current_class->name;
  }

  std::string dest = new_class->get_string();
  dest += PROTOBJ_SUFFIX;
  emit_load_address(ACC, dest.c_str(), s);
  emit_jal("Object.copy", s);

  dest = new_class->get_string();
  dest += CLASSINIT_SUFFIX;
  emit_jal(dest.c_str(), s);
}

void isvoid_class::code(ostream &s, Environment env) {
  e1->code(s, env);

  emit_move(T1, ACC, s);
  emit_load_bool(ACC, BoolConst(1), s);
  emit_beq(T1, ZERO, label_count, s);
  emit_load_bool(ACC, BoolConst(0), s);
  emit_label_def(label_count++, s);
}

void no_expr_class::code(ostream &s, Environment env) {
  emit_move(ACC, ZERO, s);
}

void object_class::code(ostream &s, Environment env) {
  std::map<Symbol, std::pair<Symbol, int>> attr_entries_table =
      env.current_class->get_attr_entries_table();
  int index;

  if ((index = env.lookup_variable(name)) != -1) {
    set_type(env.lookup_variable_type(name));
    emit_load(ACC, index + 1, SP, s);
    if (cgen_Memmgr == 1) {
      emit_addiu(A1, SP, 4 * (index + 1), s);
      emit_gc_assign(s);
    }
  } else if ((index = env.lookup_parameter(name)) != -1) {
    emit_load(ACC, index + 3, FP, s);
    if (cgen_Memmgr == 1) {
      emit_addiu(A1, FP, 4 * (index + 3), s);
      emit_gc_assign(s);
    }
  } else if (attr_entries_table.find(name) != attr_entries_table.end()) {
    set_type(attr_entries_table[name].first);
    index = attr_entries_table[name].second;
    emit_load(ACC, index + 3, SELF, s);
    if (cgen_Memmgr == 1) {
      emit_addiu(A1, SELF, 4 * (index + 3), s);
      emit_gc_assign(s);
    }
  } else if (name == self) {
    emit_move(ACC, SELF, s);
  } else {
    exit(EXIT_FAILURE);
  }
}
