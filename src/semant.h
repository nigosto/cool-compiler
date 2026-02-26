#ifndef SEMANT_H_
#define SEMANT_H_

#include "cool-tree.h"
#include "cool-tree.handcode.h"
#include "list.h"
#include "stringtab.h"
#include "symtab.h"
#include <assert.h>
#include <iostream>
#include <list>
#include <map>
#include <unordered_map>
#include <utility>
#include <vector>

#define TRUE 1
#define FALSE 0

class ClassTable;
typedef ClassTable *ClassTableP;

// This is a structure that may be used to contain the semantic
// information such as the inheritance graph.  You may use it or not as
// you like: it is only here to provide a container for the supplied
// methods.

class ClassTable {
private:
  int semant_errors;
  void install_basic_classes();
  std::ostream &error_stream;
  std::map<Symbol, Class_> classes;
    
public:
  ClassTable(Classes);
  int errors() { return semant_errors; }
  std::ostream &semant_error();
  std::ostream &semant_error(Class_ c);
  std::ostream &semant_error(Symbol filename, tree_node *t);
  
  Symbol lub(const Symbol &lhs, const Symbol &rhs, TypeEnvironment typeenv) const;
  void add_class(Symbol name, Class_ class_);
  std::map<Symbol, Class_>::iterator find_class(Symbol name);
  std::map<Symbol, Class_>::iterator end();
  bool inherits(Symbol child, Symbol parent) const;
  std::list<Symbol> get_inheritance(const Symbol& class_, TypeEnvironment typeenv) const;
  std::vector<Class_> get_classes() const;
};

struct TypeEnvironment {
  SymbolTable<Symbol, Symbol> *O;
  std::unordered_map<Symbol, SymbolTable<Symbol, method_class>> M;
  ClassTable *table;
  Class_ C;
};

#endif
