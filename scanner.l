%option noyywrap
%option yylineno

%{
/* Copyright (c) 2005-2026  Matteo Corti <matteo@corti.li>
 * This file is part of roll
 *
 * You may distribute this file under the terms the GNU General Public
 * License.  See the file COPYING for more information.
 */

#include <limits.h>
#include "parser.h"

#ifdef DEBUG
  extern int debug_flag;
#endif

%} 

%%

[0-9]+      {

    errno = 0;
    long number =  strtol( yytext, NULL, 10);
    if ( errno != 0 && errno != ERANGE && number == 0 ) {
        printf("Error: incorrect number %s\n", yytext);
        exit(EXIT_FAILURE);
    }
    // we only accept integers
    if ( number > INT_MAX ) {
        printf("Error: %s is too large\n", yytext );
        exit(EXIT_FAILURE);
    }
    yylval.int_type = (int)number;

#ifdef DEBUG
    if (debug_flag > 0) {
      printf("[DBG] [SCAN] NUMBER = %i\n", yylval.int_type);
    }
#endif

    return NUMBER;
}
"+-"       { return PLUS_MINUS; }
"±"         { return PLUS_MINUS; }
\+          { return PLUS;    }

\-          {

#ifdef DEBUG
  if (debug_flag > 0) {
    printf("[DBG] [SCAN] MINUS\n");
  }
#endif

return MINUS;
}

["*"x]     { return TIMES;   }
\/          { return DIV;     }

d|D|w|W|t|T {
#ifdef DEBUG
  if (debug_flag > 0) {
    printf("[DBG] [SCAN] DICE\n");
  }
#endif
return DICE;
}

 /* Leave longer side counts such as D666 to the number scanner. */
D66[0-9]    { yyless(1); return DICE; }
D66 {
#ifdef DEBUG
  if (debug_flag > 0) {
    printf("[DBG] [SCAN] D66\n");
  }
#endif
return D66;
}

[1-3]?[dD][bB] {
  yylval.int_type = yyleng == 2 ? 1 : yytext[0] - '0';
  return BLOCK;
}
"for"       { return FOR;     }
"against"   { return AGAINST; }

f|F         { return FUDGE;   }
"-"[hH]     { return DROP_HIGH; }
"-"[lL]     { return DROP_LOW;  }
h|H|k|K     { return HIGH;    }
l|L         { return LOW;     }
X           { return X;       }

"("         { return LPAREN;  }
")"         { return RPAREN;  }
"{"         { return LCURLY;  }
"}"         { return RCURLY;  }
">"         { return GT; }
">="        { return GE; }
"<"         { return LT; }
"<="        { return LE; }
"!="        { return NE; }
"!"         { return EXPLODE; }
"<>"        { return NE; }
"%"         { return PERCENT; }
,           { return COMMA;   }
[[:blank:]] /* ignore spaces */
.           { printf("Error: unknown symbol '%s'\n", yytext); exit(EXIT_FAILURE); }

%%
