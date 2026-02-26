#include "cool-tree.h"
#include "emit.h"
#include "symtab.h"
#include <algorithm>
#include <assert.h>
#include <iterator>
#include <map>
#include <stdio.h>
#include <utility>
#include <vector>

enum Basicness { Basic, NotBasic };
#define TRUE 1
#define FALSE 0

class CgenClassTable;
typedef CgenClassTable *CgenClassTableP;

class CgenNode;
typedef CgenNode *CgenNodeP;

class CgenClassTable : public SymbolTable<Symbol, CgenNode> {
private:
  List<CgenNode> *nds;
  ostream &str;
  int stringclasstag;
  int intclasstag;
  int boolclasstag;

  // The following methods emit code for
  // constants and global declarations.

  void code_global_data();
  void code_global_text();
  void code_bools(int);
  void code_select_gc();
  void code_constants();
  void code_class_name_table();
  void code_class_object_table();
  void code_dispatch_tables();
  void code_dispatch_table(CgenNodeP nd);
  void code_protobject(CgenNodeP);
  void code_protobjects();
  void code_initializers();
  void code_initializer(CgenNodeP nd);
  void code_method(CgenNodeP nd, method_class *m);
  void code_class_methods(CgenNodeP nd);
  void code_all_methods();

  int get_numof_attrs(CgenNodeP);
  // The following creates an inheritance graph from
  // a list of classes.  The graph is implemented as
  // a tree of `CgenNode', and class names are placed
  // in the base class symbol table.

  void install_basic_classes();
  void install_class(CgenNodeP nd);
  void install_classes(Classes cs);
  void build_inheritance_tree();
  void set_relations(CgenNodeP nd);

public:
  CgenClassTable(Classes, ostream &str);
  void code();
  CgenNodeP root();
  List<CgenNode> *nodes() { return nds; }
  CgenNodeP get_node(Symbol name);
  int get_class_tag(CgenNodeP);
};

class CgenNode : public class__class {
private:
  CgenNodeP parentnd;       // Parent of class
  List<CgenNode> *children; // Children of class
  Basicness basic_status;   // `Basic' if class is basic
                            // `NotBasic' otherwise
  std::map<Symbol, std::pair<Symbol, int>> dispatch_entries_table;
  std::map<Symbol, Symbol> dispatch_methods_table;
  std::map<Symbol, std::pair<Symbol, int>> attr_entries_table;

  std::vector<method_class *> methods;
  std::vector<attr_class *> attributes;

public:
  CgenNode(Class_ c, Basicness bstatus, CgenClassTableP class_table);
  std::vector<CgenNodeP> get_parents();
  std::map<Symbol, std::pair<Symbol, int>> &get_dispatch_entries_table();
  std::map<Symbol, Symbol> &get_dispatch_methods_table();
  std::vector<method_class *> &get_methods();
  std::map<Symbol, std::pair<Symbol, int>> &get_attr_entries_table();
  std::vector<attr_class *> &get_attributes();

  void add_child(CgenNodeP child);
  List<CgenNode> *get_children() { return children; }
  void set_parentnd(CgenNodeP p);
  CgenNodeP get_parentnd() { return parentnd; }
  int basic() { return (basic_status == Basic); }
};

class Environment {
private:
  std::vector<Symbol> parameters;
  std::vector<std::pair<Symbol, Symbol>> variables;
  std::vector<int> scopes;

public:
  CgenNodeP current_class;

  Environment() : current_class(nullptr) {}

  void enter_scope() { scopes.push_back(0); }

  void exit_scope() {
    for (int i = 0; i < scopes[scopes.size() - 1]; ++i) {
      variables.pop_back();
    }
    scopes.pop_back();
  }

  int lookup_parameter(Symbol symbol) {
    std::vector<Symbol>::reverse_iterator it =
        std::find(parameters.rbegin(), parameters.rend(), symbol);
    return it == parameters.rend()
               ? -1
               : static_cast<int>(std::distance(parameters.rbegin(), it));
  }

  int lookup_variable(Symbol symbol) {
    std::vector<std::pair<Symbol, Symbol>>::reverse_iterator it = std::find_if(
        variables.rbegin(), variables.rend(),
        [&](const std::pair<Symbol, Symbol> &s) { return s.first == symbol; });
    return it == variables.rend()
               ? -1
               : static_cast<int>(std::distance(variables.rbegin(), it));
  }

  Symbol& lookup_variable_type(Symbol symbol) {
    return std::find_if(
        variables.rbegin(), variables.rend(),
        [&](const std::pair<Symbol, Symbol> &s) { return s.first == symbol; })->second;
  }

  void add_parameter(Symbol symbol) { parameters.push_back(symbol); }
  void add_variable(Symbol symbol, Symbol type) { variables.push_back(std::make_pair(symbol, type)); }
};

class BoolConst {
private:
  int val;

public:
  BoolConst(int);
  void code_def(ostream &, int boolclasstag);
  void code_ref(ostream &) const;
};
