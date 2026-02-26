%{
#include <cool-parse.h>
#include <stringtab.h>
#include <utilities.h>
#include <string>
#include <iostream>

/* The compiler assumes these identifiers. */
#define yylval cool_yylval
#define yylex  cool_yylex

/* Max size of string constants */
#define MAX_STR_CONST 1025
#define YY_NO_UNPUT   /* keep g++ happy */

extern FILE *fin; /* we read from this file */

/* define YY_INPUT so we read from the FILE fin:
 * This change makes it possible to use this scanner in
 * the Cool compiler.
 */
#undef YY_INPUT
#define YY_INPUT(buf,result,max_size) \
	if ( (result = fread( (char*)buf, sizeof(char), max_size, fin)) < 0) \
		YY_FATAL_ERROR( "read() in flex scanner failed");

char string_buf[MAX_STR_CONST]; /* to assemble string constants */
char *string_buf_ptr;

extern int curr_lineno;
extern int verbose_flag;

int nested_comments_count = 0;

extern YYSTYPE cool_yylval;

/*
 *  Add Your own definitions here
 */

%}

/*
 * Define names for regular expressions here.
 */

%START MULTI_LINE_COMMENT
%START SINGLE_LINE_COMMENT
%START STRING

DIGIT [0-9]
SMALL_LETTER [a-z]
CAPITAL_LETTER [A-Z]

DARROW =>
ASSIGN <-
LE <=

ELSE (e|E)(l|L)(s|S)(e|E)
IF (i|I)(f|F)
FI (f|F)(i|I)
CLASS (c|C)(l|L)(a|A)(s|S)(s|S)
IN (i|I)(n|N)
INHERITS (i|I)(n|N)(h|H)(e|E)(r|R)(i|I)(t|T)(s|S)
LET (l|L)(e|E)(t|T)
LOOP (l|L)(o|O)(o|O)(p|P)
POOL (p|P)(o|O)(o|O)(l|L)
THEN (t|T)(h|H)(e|E)(n|N)
WHILE (w|W)(h|H)(i|I)(l|L)(e|E)
CASE (c|C)(a|A)(s|S)(e|E)
ESAC (e|E)(s|S)(a|A)(c|C)
OF (o|O)(f|F)
NEW (n|N)(e|E)(w|W)
ISVOID (i|I)(s|S)(v|V)(o|O)(i|I)(d|D)
NOT (n|N)(o|O)(t|T)

TRUE t(r|R)(u|U)(e|E)
FALSE f(a|A)(l|L)(s|S)(e|E)
INT {DIGIT}+

TYPE {CAPITAL_LETTER}({SMALL_LETTER}|{CAPITAL_LETTER}|{DIGIT}|_)*
IDENTIFIER {SMALL_LETTER}({SMALL_LETTER}|{CAPITAL_LETTER}|{DIGIT}|_)*

WHITESPACE [ \f\r\t\v]+
%%

<INITIAL,MULTI_LINE_COMMENT>"(*" { 
  ++nested_comments_count;
  BEGIN MULTI_LINE_COMMENT; 
}

<MULTI_LINE_COMMENT>[^\n(*]* {}
<MULTI_LINE_COMMENT>[(*] {}

<MULTI_LINE_COMMENT>"*)" { 
  --nested_comments_count;
  if(nested_comments_count == 0) {
    BEGIN INITIAL;
  }
}

<MULTI_LINE_COMMENT><<EOF>> {
  cool_yylval.error_msg = "EOF in comment";
  BEGIN INITIAL;
  return ERROR;  
}

"*)" {
  cool_yylval.error_msg = "Unmatched *)";
  return ERROR;
}

<INITIAL>"--" { BEGIN SINGLE_LINE_COMMENT; }

<SINGLE_LINE_COMMENT>.* {}

<SINGLE_LINE_COMMENT>\n { 
  ++curr_lineno;
  BEGIN INITIAL; 
}

<INITIAL>\" {
  BEGIN STRING;
  yymore();
}

<STRING>[^\n\\\"]* { yymore(); }

<STRING>\\[^\n] { yymore(); }

<STRING>\\\n {
  ++curr_lineno;
  yymore();
}

<STRING>\n {
  ++curr_lineno;
  yylval.error_msg = "Unterminated string constant";
  BEGIN INITIAL;
  return ERROR;
}

<STRING><<EOF>> {
  cool_yylval.error_msg = "EOF in string constant";
  yyrestart(yyin);
  BEGIN INITIAL;
  return ERROR;  
}

<STRING>\" {
  std::string token(yytext, yyleng);

  token = token.substr(1, token.length() - 2);

  std::string result = "";

  for(size_t i = 0; i < token.length(); ++i) {
    if(token[i] == '\0') {
      yylval.error_msg = "String contains null character.";
      BEGIN INITIAL;
      return ERROR;
    }

    if(token[i] == '\\' && i != token.length() - 1) {
      if(token[i+1] == 'n') {
        result += "\n";
        ++i;
      } else if (token[i+1] == 'b') {
        result += "\b";
        ++i;
      } else if (token[i+1] == 't') {
        result += "\t";
        ++i;
      } else if (token[i+1] == 'f') {
        result += "\f";
        ++i;
      } else if (token[i+1] == '\\') {
        result += '\\';
        ++i;
      }
    } else {
      result += token[i];
    }
  }

  if(result.length() >= MAX_STR_CONST) {
    yylval.error_msg = "String constant too long";
    BEGIN INITIAL;
    return ERROR;
  }

  cool_yylval.symbol = stringtable.add_string(result.data());
  BEGIN INITIAL;
  return STR_CONST;
}

{DARROW} { return DARROW; }
{ASSIGN} { return ASSIGN; }
{LE} { return LE; }

{ELSE} { return ELSE; }
{IF} { return IF; }
{FI} { return FI; }
{CLASS} { return CLASS; }
{IN} { return IN; }
{INHERITS} { return INHERITS; }
{LET} { return LET; }
{LOOP} { return LOOP; }
{POOL} { return POOL; }
{THEN} { return THEN; }
{WHILE} { return WHILE; }
{CASE} { return CASE; }
{ESAC} { return ESAC; }
{OF} { return OF; }
{NEW} { return NEW; }
{ISVOID} { return ISVOID; }
{NOT} { return NOT; }

{TRUE} {
  cool_yylval.boolean = true;
  return BOOL_CONST;
}

{FALSE} {
  cool_yylval.boolean = false;
  return BOOL_CONST;
}

{INT} {
  cool_yylval.symbol = inttable.add_string(yytext);
  return INT_CONST;
}

{TYPE} {
  cool_yylval.symbol = idtable.add_string(yytext);
  return TYPEID;
}

{IDENTIFIER} {
  cool_yylval.symbol = idtable.add_string(yytext);
  return OBJECTID;
}

{WHITESPACE} {}

"\n" { curr_lineno++; }

"+" { return static_cast<int>('+'); }
"-" { return static_cast<int>('-'); }
"*" { return static_cast<int>('*'); }
"/" { return static_cast<int>('/'); }
"~" { return static_cast<int>('~'); }
"<" { return static_cast<int>('<'); }
"=" { return static_cast<int>('='); }
"(" { return static_cast<int>('('); }
")" { return static_cast<int>(')'); }
"." { return static_cast<int>('.'); }
";" { return static_cast<int>(';'); }
":" { return static_cast<int>(':'); }
"," { return static_cast<int>(','); }
"@" { return static_cast<int>('@'); }
"{" { return static_cast<int>('{'); }
"}" { return static_cast<int>('}'); }

<*>.|\n {
  cool_yylval.error_msg = yytext;
  return ERROR;
}

%%