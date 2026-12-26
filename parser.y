%{

  /* Copyright (c) 2005-2026  Matteo Corti <matteo@corti.li>
   * This file is part of roll
   *
   * You may distribute this file under the terms the GNU General Public
   * License.  See the file COPYING for more information.
   */

#include <roll.h>
#include <stdio.h>

#define YYDEBUG 1
  
  int positive_flag = FALSE;
  
  int  yylex (void);
  void yyerror (char const *);

  extern int sum_flag;

#ifdef DEBUG
  extern int debug_flag;
#endif
  
%}

%initial-action
{
#ifdef DEBUG
  if (debug_flag > 0) { 
    yydebug=1;
  }
#endif
  
};

%union{
  struct ir_node * node;
  int              int_type;
}

%token END 0
%token <int_type> BLOCK
%token FOR AGAINST
%token COMMA
%token DICE
%token D66
%token DIV
%token EXPLODE
%token FUDGE
%token DROP_HIGH DROP_LOW
%token HIGH
%token LCURLY
%token LOW
%token LPAREN
%token MINUS
%token PERCENT
%token PLUS PLUS_MINUS
%token RCURLY
%token RPAREN
%token TIMES
%token X
%token LE
%token LT
%token GE
%token GT
%token NE
%token <int_type> NUMBER

%type <int_type> block_choice
%type <node> dice
%type <node> filtered_dice pool filters
%type <int_type> comparator
%type <node> term signed_die signed_term
%type <node> factor
%type <node> expression
%type <node> expression_list
%type <int_type> top_level_expression
%type <int_type> top_level_expression_list

%start roll

%%

roll : top_level_expression_list {      
    if (sum_flag == TRUE) {
      printf("sum: %i\n", $1);
    }  
}
| BLOCK block_choice END {
    roll_block_dice($1, $2);
}
| MINUS BLOCK END {
    if ($2 < 2) {
      error("Negative block counts must be -2 or -3");
    }
    roll_block_dice($2, TRUE);
}
;

block_choice : /* empty */ { $$ = FALSE; }
| FOR     { $$ = FALSE; }
| AGAINST { $$ = TRUE; }
;

top_level_expression_list : top_level_expression {

#ifdef DEBUG  
  debug("top_level_expression_list : top_level_expression");
#endif
  
  if (! positive_flag || $1 > 0) {
    $$ = $1;
  } else {
    $$ = 0;
  }
  
}
| top_level_expression COMMA top_level_expression_list {
  $$ = $1 + $3;
}
;

top_level_expression : expression {

#ifdef DEBUG
  if (debug_flag > 0) {
    print_tree("tree", $1, 0);
  }
#endif

  $$ = roll_expression($1, TRUE);
}
| LCURLY expression_list RCURLY {

#ifdef DEBUG
  if (debug_flag > 0) {
    print_tree("tree", $2, 0);
  }
#endif

  $$ = roll_expression($2, TRUE);

 }
| NUMBER LCURLY expression_list RCURLY {
  
  int repetitions = $1;
  int i;
  int res;
  int sum = 0;

#ifdef DEBUG
  if (debug_flag > 0) {
    print_tree("tree", $3, 0);
  }
#endif
  
  for (i = 0; i < repetitions; i++) {
    res = roll_expression($3, TRUE);
    if (sum_flag == TRUE) {
      printf("sum: %i\n", res);
      sum += res;
    }

  }

  $$ = sum;
  
}
;

expression_list : expression {
  $$ = $1;
}
| expression COMMA expression_list {
  $1->next = $3;
  $$ = $1;
}
;

expression : term {

#ifdef DEBUG
  if (debug_flag > 0) {
    printf("[DBG] [PARSE] expression : term\n");
  }
#endif

  $$ = $1;

 }
| expression signed_term {
  $$ = new_op(OP_PLUS, $1, $2);
}
| expression PLUS term {

#ifdef DEBUG
  if (debug_flag > 0) {
    printf("[DBG] [PARSE] expression : expression PLUS term\n");
  }
#endif

  $$ = new_op(OP_PLUS, $1, $3);

 }
| expression MINUS term {

#ifdef DEBUG
  if (debug_flag > 0) {
    printf("[DBG] [PARSE] expression : expression MINUS term\n");
  }
#endif
  
  $$ = new_op(OP_MINUS, $1, $3);
  
}
;

/* The sign also acts as the addition operator in 10+-d6. */
signed_die : PLUS_MINUS DICE NUMBER {
  $$ = new_signed_die($3, FALSE);
}
| PLUS_MINUS DICE NUMBER EXPLODE {
  $$ = new_signed_die($3, TRUE);
}
;

signed_term : signed_die { $$ = $1; }
| signed_die TIMES NUMBER { $$ = new_op(OP_TIMES, $1, new_number($3)); }
| signed_die DIV NUMBER   { $$ = new_op(OP_DIV, $1, new_number($3)); }
;

factor : pool          { $$ = $1; }
| signed_die           { $$ = $1; }
| filtered_dice        { $$ = $1; }
| NUMBER               { $$ = new_number($1); }
;

pool : NUMBER filtered_dice { $$ = new_op(OP_REP, new_number($1), $2); }
| pool HIGH NUMBER { $$ = select_dice($1, TRUE, $3); }
| pool LOW NUMBER  { $$ = select_dice($1, FALSE, $3); }
| pool HIGH X      { $$ = select_dice($1, FALSE, -1); }
| pool LOW X       { $$ = select_dice($1, TRUE, -1); }
| pool DROP_HIGH   { $$ = select_dice($1, FALSE, -1); }
| pool DROP_LOW    { $$ = select_dice($1, TRUE, -1); }
;

term     : factor {
  $$ = $1;
}
| factor TIMES NUMBER {
  $$ = new_op(OP_TIMES, $1, new_number($3));
}
| factor DIV NUMBER {
  $$ = new_op(OP_DIV, $1, new_number($3));
}
| NUMBER TIMES factor {
  $$ = new_op(OP_TIMES, new_number($1), $3);
}
| NUMBER DIV factor {
  $$ = new_op(OP_DIV, new_number($1), $3);
}
| LPAREN expression RPAREN {
  $$ = $2;
}
;

filtered_dice : dice { $$ = $1; }
| dice EXPLODE { $$ = new_exploding_dice($1); }
| dice filters { $$ = new_filtered_dice($1, $2); }
;

filters : comparator NUMBER { $$ = new_op($1, new_number($2), NULL); }
| filters comparator NUMBER { $$ = new_op($2, new_number($3), $1); }
;

comparator : GT { $$ = OP_GT; }
| GE { $$ = OP_GE; }
| LT { $$ = OP_LT; }
| LE { $$ = OP_LE; }
| NE { $$ = OP_NE; }
;

dice       : DICE NUMBER {
  $$ = new_dice(new_number($2));
 }
| DICE {
  $$ = new_dice(new_number(6));
  }
| D66 {
  $$ = new_dice(new_number(D66_DICE));
}
| DICE PERCENT {
  $$ = new_dice(new_number(HUNDRED));
 }
| DICE DICE NUMBER NUMBER {
    $$ = new_op(OP_PLUS, new_op(OP_TIMES, new_dice(new_number(6)), new_number(10)), new_dice(new_number(6)));
 }
| DICE FUDGE {
  $$ = new_dice(new_number(FUDGE_DICE));
 }
| DICE NUMBER X {
   $$ = new_op(OP_TIMES, new_dice(new_number($2)), new_dice(new_number($2)) );
 }
;

%%

void yyerror (char const * message) {
  fprintf(stderr, "%s\n", message);
  exit(EXIT_FAILURE);
}


