/* Copyright (c) 2005-2026  Matteo Corti
 * This file is part of roll
 *
 * You may distribute this file under the terms the GNU General Public
 * License.  See the file COPYING for more information.
 */

/*!
 * \file   roll.c
 * \author Matteo Corti
 * \brief  The main application file
 */

#include "roll.h"
#include "parser.h"

int yyparse(void);

int sum_flag     = FALSE; /**< command line argument: sum series     */
static int test         = 0; /**< command line argument: test run (no random results) */
static int verbose_flag = FALSE; /**< command line argument: verbose output */
static int version_flag = FALSE; /**< command line argument: version        */

extern int positive_flag; /**< command line argument: allow only positive results */

/** Not defined in the automatically generated header files */
#ifndef YY_TYPEDEF_YY_BUFFER_STATE
#define YY_TYPEDEF_YY_BUFFER_STATE
typedef struct yy_buffer_state *YY_BUFFER_STATE;
#endif
YY_BUFFER_STATE yy_scan_string ( const char *yy_str  );
void yy_delete_buffer ( YY_BUFFER_STATE b );

#ifdef DEBUG
int debug_flag = 0; /**< command line argument: debug output */
#endif

#ifdef DEBUG
void debug( char * message ) {
  if ( debug_flag > 0 ) {
    printf("[DBG] %s\n", message);
  }
}
#endif

/*!
 * \brief Prints the program's usage
 */
void usage() {
  
  printf("\nusage: %s [OPTION] expression\n\n", PACKAGE_NAME);
  printf("Options\n");
  printf(" -p, --positive     allow only positive results\n");
  printf(" -h, --help         show this help screen\n");
  printf(" -s, --sum-series   show the sum of roll series\n");
  printf(" -t, --test         the result of the dice is always 3 (for testing purposes)\n");
  printf(" -v, --verbose      increase verbosity\n");
  printf("     --version      prints the program version and exits\n");
#ifdef DEBUG
  printf(" -d, --debug        debugging output\n");
#endif
  printf("\nStack filters before keep/drop modifiers, e.g. '4d6>1<6k3-L'\n");
  printf("\nEven-odd dice: +-d6 or ±d6 adds even faces and subtracts odd faces.\n");
  printf("Use '+-d6!' to count consecutive repeats of an initial 5 or 6.\n");
  printf("\nExploding dice: append ! to roll again and add on every maximum (e.g. 2d6!)\n");
  printf("\nBlock dice: db, 2db, 3db, 2db for, 2db against, -- -2db, -- -3db\n");
  printf("\nPlease see the %s(1) man page for full documentation\n\n", PACKAGE_NAME);

}

/*!
 * \brief          Prints the specified error message and exits with a failure status
 * \param[message] error message
 */
void error(char * message) {
  fprintf(stderr, "\nError: %s\n", message);
  exit(EXIT_FAILURE);
}

/* Block faces are choices, so keep them out of the numeric evaluator. */
void roll_block_dice(int count, int defender) {
  static const char *const faces[] = {
    "Attacker Down", "Both Down", "Push", "Push", "Defender Stumbles", "Defender Down"
  };

  for (int i = 0; i < count; ++i) {
    printf("%s%s", i ? ", " : "", faces[roll(6) - 1]);
  }
  if (count > 1) {
    printf(" (%s chooses)", defender ? "defender" : "attacker");
  }
  putchar('\n');
}

/*!
 * \brief        Wrapper for roll(int dice) translates special dices (e.g., d%)
 * \param[sides] Sides of the dice
 */
int roll_dice(int sides) {

  int result = 0;
  
  if ( sides == HUNDRED ) {
    
    /* d100 -> d10*10+d10 */
    
    int d10 = roll(10);
    if (verbose_flag) {
      printf("d10 -> %i\n", d10);
    }
    d10 = d10 % 10;
    
    int d1 = roll(10);
    if (verbose_flag) {
      printf("d10 -> %i\n", d1);
    }
    d1 = d1 % 10;
    
    if (d1 == 0 && d10 == 0) {
      result = 100;
    } else if (d10 == 0) {
      result = d1;
    } else {
      result = d10*10 + d1;
    }

  } else if ( sides == D66_DICE ) {
    int tens = roll_dice(6);
    int units = roll_dice(6);
    result = tens * 10 + units;

  } else if ( sides == FUDGE_DICE ) {

    result = roll(3) - 2;

    if (verbose_flag) {

      switch (result) {
      case -1:
        printf("dF -> -\n");
        break;
      case 0:
        printf("dF -> o\n");
        break;
      case 1:
        printf("dF -> +\n");
        break;        
      }
    }
    
  } else {
    
    result = roll(sides);
    
    if (verbose_flag) {
      printf("d%i -> %i\n", sides, result);
    }

  }

  return result;
  
}

/*!
 * \brief       Rolls an n-sided dice
 * \param[dice] Number of sides of the rolled dice
 * \return      Result of the dice roll
 */
int roll(int dice) {

  /* 
   * In: W. H. Press et al,Numerical Recipes in C: The Art of
   * Scientific Computing.  New York, Cambridge University Press,
   * 1992, 2nd ed., p. 277
   *
   * "If you want to generate a random integer between 1 
   *  and 10, you should always do it by using high-order
   *  bits, as in
   *
   *  j=1+(int) (10.0*rand()/(RAND_MAX+1.0));
   */

  int res;

  if (dice == 0) {
      res = 0;
  } else {

      if ( ! test ) {
      
#if defined HAVE_SRANDOMDEV || defined HAVE_SRANDOM
          res = 1+(int)(((double)dice)*random()/(RAND_MAX+1.0));
#else
          res = 1+(int)(((double)dice)*rand()/(RAND_MAX+1.0));
#endif

      } else {

          res = test;
      }

  }
  
  return res;

}

#ifdef HAVE_SRANDOM
/*!
 * \brief       Try to initialize random from /dev/urandom, otherwise fallback on srandom(time(0))
 */
static void urandom_init() {
  FILE* urandom = fopen("/dev/urandom", "rb");
  if (urandom) {
    unsigned int seed = 0;
    fread(&seed, sizeof(seed), 1, urandom);
    fclose(urandom);
    srandom(seed ^ time(NULL));
  }
  else
    srandom(time(NULL));
}
#endif

/*!
 * \brief       Main program
 * \param[argc] Number of command line arguments
 * \param[argv] Array of strings with the command line arguments
 * \return      Exit status
 */
int main(int argc, char **argv) {

  char   expression[EXPRESSION_SIZE];
  int    expression_size;

#ifdef DEBUG
  debug("[DBG] Debug mode enabled");
#endif

  
#ifdef HAVE_SRANDOMDEV
  srandomdev();
#elif defined HAVE_SRANDOM
  urandom_init();
#else
  srand(time(NULL));
#endif
     
  while (TRUE) {

    static struct option long_options[] = {
      {"sum-series",  no_argument,       NULL, 's'},
      {"positive",    no_argument,       NULL, 'p'},
      {"test",        no_argument,       NULL, 't'},
      {"verbose",     no_argument,       NULL, 'v'},
      {"version",     no_argument,       &version_flag, TRUE},
      {"help",        no_argument,       NULL, 'h'},
#ifdef DEBUG
      {"debug",       no_argument,       NULL, 'd'},
#endif
      {NULL, 0, NULL, 0}
    };

    /* getopt_long stores the option index here. */
    int option_index = 0;

    int c;
    
#ifdef DEBUG
    c = getopt_long (argc, argv, "hvsptd",
		     long_options, &option_index);
#else
    c = getopt_long (argc, argv, "hvspt",
		     long_options, &option_index);
#endif
    
    /* Detect the end of the options. */
    if (c == -1)
      break;
     
    switch (c) {

    case 'v':
      verbose_flag = TRUE;
      break;

    case 's':
      sum_flag = TRUE;
      break;
      
    case 'p':
      positive_flag = TRUE;
      break;

    case 'h':
      usage();
      exit(0);

    case 't':
      test = 3; /* value to be used as a fix result of a dice roll */
      break;

    case '?':
      usage();
      /* getopt_long already printed an error message. */
      exit(EXIT_SUCCESS);

#ifdef DEBUG
    case 'd':
      debug_flag++;
      break;      
#endif
      
    case 0:
      break;

    default:
      abort ();
    }

  }

  if (version_flag) {
    printf("%s %s\n", PACKAGE_NAME, PACKAGE_VERSION);
    exit(EXIT_SUCCESS);
  }      

  argc -= optind;
  argv += optind;         
  
  /* build string to parse */
  expression[0] = '\0';
  expression_size = 0;
  while(argc>0) {
    expression_size += strlen(*argv);
    if (expression_size >= EXPRESSION_SIZE) {
      error("Expression too long!\n");
    }
    strncat(expression, *argv, EXPRESSION_SIZE-1);
    argc--;
    argv++;
  }
  
  if (expression_size > 0) {

#ifdef DEBUG
    debug(expression);
#endif
    
    YY_BUFFER_STATE scan_buffer = yy_scan_string(expression);

#ifdef DEBUG
    debug("expression scanned");
#endif
    
    yyparse();
    yy_delete_buffer(scan_buffer);

#ifdef DEBUG
    debug("expression parsed\n");
#endif

  } else {
    error("No expression provided!\nPlease use the \"-h\" option.\n");
    exit(EXIT_FAILURE);
  }

  return 0;

}

/*!
 * \brief  Allocates a new IR node
 * \return Newly allocated node
 */
struct ir_node * allocate_node ( void  ) {

  struct ir_node * node = malloc(sizeof(struct ir_node));
  if (node == NULL) {
    error("Out of memory\n");
    exit(EXIT_FAILURE);
  }

  /* initialize default values */
  node->left  = NULL;
  node->right = NULL;
  node->next  = NULL;
  node->op    = 0;
  node->value = 0;
  
  return node;
  
}

/*!
 * \brief         Allocates a new NUMBER node
 * \param[number] Number value
 * \return        A NUMBER node
 */
struct ir_node * new_number ( int number ) {

  struct ir_node * node = allocate_node();
  node->op    = OP_NUMBER;
  node->value = number;

  return node;

}

/*!
 * \brief     Comparison function for qsort
 * \param[p1] First integer
 * \param[p2] Second integer
 * \return    1 if p1 > p2, -1 if p1 < p2 and 0 if p1 and p2 are equal
 */
int compare(const void * p1, const void * p2) {

  const int i1 = *((const int *)p1);
  const int i2 = *((const int *)p2);

  if (i1 > i2) {
    return 1;
  } else if (i1 < i2) {
    return -1;
  } else {
    return 0;
  }
  
}

/*!
 * \brief        Allocates a new OP node
 * \param[op]    Operation
 * \param[left]  Left operand
 * \param[right] Right operand
 * \return       An OP node
 */
struct ir_node * new_op ( unsigned short int op, struct ir_node * left, struct ir_node * right) {

  struct ir_node * node = allocate_node();
  node->op    = op;
  node->value = 0;
  node->left  = left;
  node->right = right;
  return node;
  
}

/*!
 * \brief        Allocates a new DICE node
 * \param[sides] A node representing the number of dice sides
 * \return       A DICE node
 */
struct ir_node * new_dice ( struct ir_node * sides) {
  
  struct ir_node * node = allocate_node();
  node->op    = OP_DICE;
  node->value = 0;
  node->right = sides;
  return node;
  
}

int checked_sum( int op1, int op2 ) {
  if ( (op2 > 0 && op1 > INT_MAX - op2) ||
       (op2 < 0 && op1 < INT_MIN - op2)) {
    error("Overflow");
  }
  return op1+op2;
}

int checked_multiplication( int op1, int op2 ) {
  if ((op1 > 0 && op2 > 0 && op1 > INT_MAX / op2) ||
      (op1 > 0 && op2 < 0 && op2 < INT_MIN / op1) ||
      (op1 < 0 && op2 > 0 && op1 < INT_MIN / op2) ||
      (op1 < 0 && op2 < 0 && op1 < INT_MAX / op2)) {
    error("Overflow");
  }
  return op1 * op2;
}

static void check_divisor( int divisor ) {
  if (divisor == 0) {
    error("Division by zero");
  }
}

static int is_direct_number( struct ir_node * node, int * value ) {
  if (node != NULL && node->op == OP_NUMBER) {
    *value = node->value;
    return TRUE;
  }
  return FALSE;
}

static int direct_dice_range( struct ir_node * node, int * min, int * max ) {
  int sides;

  if (node == NULL || node->op != OP_DICE ||
      !is_direct_number(node->right, &sides)) {
    return FALSE;
  }

  if (sides == HUNDRED) {
    *min = 1;
    *max = 100;
    return TRUE;
  }

  if (sides == D66_DICE) {
    *min = 11;
    *max = 66;
    return TRUE;
  }

  if (sides == FUDGE_DICE) {
    *min = -1;
    *max = 1;
    return TRUE;
  }

  if (sides <= 0) {
    error("Dice must have a positive number of sides");
  }

  *min = 1;
  *max = sides;
  return TRUE;
}

struct ir_node *new_signed_die(int sides, int explode) {
  if (sides < 1 || (explode && sides == 1)) {
    error("Signed dice need a positive side count and at least two sides to explode");
  }
  struct ir_node *node = new_op(OP_SIGNED, NULL, new_number(sides));
  node->value = explode;
  return node;
}

static int roll_signed_die(int sides, int explode) {
  int face = roll_dice(sides);
  int contribution = face % 2 ? -face : face;
  int total = contribution;

  /* The two largest faces are the highest even and highest odd.
   * Only repeats of the original face score, even if the other
   * extreme ends the chain. */
  if (explode && (face == sides || face == sides - 1)) {
    if (test) error("Fixed test roll would explode forever");
    while (roll_dice(sides) == face) {
      total = checked_sum(total, contribution);
    }
  }
  return total;
}

struct ir_node *new_exploding_dice(struct ir_node *dice) {
  int min, max;
  if (!direct_dice_range(dice, &min, &max) || min == max || min < 1) {
    error("Exploding dice require at least two positive faces");
  }
  return new_op(OP_EXPLODE, dice, new_number(max));
}

/* A sequence of keep/drop operations always leaves one sorted slice.
 * Store its offset in right and its length in value. A count of -1
 * drops one die from the opposite end. */
struct ir_node *select_dice(struct ir_node *pool, int highest, int count) {
  if (pool->op == OP_REP) {
    pool = new_op(OP_SELECT, pool, new_number(0));
    pool->value = pool->left->left->value;
  }
  if (count == -1) {
    if (pool->value <= 1) error("Cannot drop the last die");
    count = pool->value - 1;
  }
  if (count > pool->value) error("Cannot keep more dice than remain");
  if (highest) pool->right->value += pool->value - count;
  pool->value = count;
  return pool;
}

static int matches_filters(const struct ir_node *filter, int value) {
  for (; filter; filter = filter->right) {
    int limit = filter->left->value;
    switch (filter->op) {
    case OP_GT: if (value <= limit) return FALSE; break;
    case OP_GE: if (value < limit) return FALSE; break;
    case OP_LT: if (value >= limit) return FALSE; break;
    case OP_LE: if (value > limit) return FALSE; break;
    case OP_NE: if (value == limit) return FALSE; break;
    }
  }
  return TRUE;
}

/* Check reachability before rerolling. For dNX, search factor pairs
 * with the smaller factor first, avoiding a scan of all N*N products. */
static int possible_result(struct ir_node *dice, struct ir_node *filters,
                           long long lo, long long hi) {
  if (lo > hi) return FALSE;
  if (dice->op == OP_TIMES) {
    int n = dice->left->right->value;
    for (long long a = 1; a <= n && a*a <= hi; ++a) {
      long long b = (lo + a - 1) / a;
      if (b < a) b = a;
      for (; b <= n && a*b <= hi; ++b) {
        if (matches_filters(filters, a*b)) return TRUE;
      }
    }
    return FALSE;
  }

  /* D66 has gaps between decades. The legacy two-die sum has
   * the same range. Other dice only have holes from exclusions. */
  int d66 = dice->op == OP_PLUS || dice->right->value == D66_DICE;
  for (long long v = lo; v <= hi; ++v) {
    if (d66 && (v % 10 < 1 || v % 10 > 6)) continue;
    if (matches_filters(filters, v)) return TRUE;
  }
  return FALSE;
}

struct ir_node *new_filtered_dice(struct ir_node *dice, struct ir_node *filters) {
  int min, max;
  if (!direct_dice_range(dice, &min, &max)) {
    min = dice->op == OP_TIMES ? 1 : 11;
    max = dice->op == OP_TIMES ? INT_MAX : 66;
  }

  /* Widen before adjusting strict bounds at INT_MAX. */
  long long lo = min, hi = max;
  for (struct ir_node *f = filters; f; f = f->right) {
    long long limit = f->left->value;
    switch (f->op) {
    case OP_GT: if (lo <= limit) lo = limit + 1; break;
    case OP_GE: if (lo < limit) lo = limit; break;
    case OP_LT: if (hi >= limit) hi = limit - 1; break;
    case OP_LE: if (hi > limit) hi = limit; break;
    }
  }
  if (!possible_result(dice, filters, lo, hi)) error("Impossible dice filter");
  return new_op(OP_FILTER, dice, filters);
}

/*!
 * \brief        Roll dices and compute expressions
 * \param[node]  The root of the expression tree to compute
 * \param[print] Set to true to print the result of the expression
 * \return       The expression value
 */
int roll_expression ( struct ir_node * node, int print ) {

  int  i;
  int  limit;
  int  return_value = 0;
  int  tmp;

  struct ir_node * cur;

  cur = node;
  while (cur != NULL) {

    int sum = 0;

    switch (cur->op) {
    
    case OP_NUMBER:
      sum = cur->value;
      break;

    case OP_REP:

      for (i = 0; i < roll_expression(cur->left, FALSE); i++) {
        sum = checked_sum( sum, roll_expression(cur->right, FALSE) );
      }
      break;
      
    case OP_DICE:
      sum = roll_dice( roll_expression(cur->right, FALSE) );
      break;
      
    case OP_SIGNED:
      sum = roll_signed_die(cur->right->value, cur->value);
      break;

    case OP_EXPLODE:
      limit = cur->right->value;
      do {
        tmp = roll_expression(cur->left, FALSE);
        sum = checked_sum(sum, tmp);
        if (test && tmp == limit) {
          error("Fixed test roll would explode forever");
        }
      } while (tmp == limit);
      break;

    case OP_PLUS:
      sum = checked_sum( roll_expression( cur->left,  FALSE ),
                         roll_expression( cur->right, FALSE ) );
      break;
      
    case OP_MINUS: {
      int lhs = roll_expression(cur->left, FALSE);
      int rhs = roll_expression(cur->right, FALSE);
      if ((rhs > 0 && lhs < INT_MIN + rhs) ||
          (rhs < 0 && lhs > INT_MAX + rhs)) error("Overflow");
      sum = lhs - rhs;
      break;
    }
      
    case OP_TIMES:
      sum = checked_multiplication( roll_expression( cur->left,  FALSE ),
                                   roll_expression( cur->right, FALSE ) );
      break;
      
    case OP_DIV: {
      int dividend = roll_expression( cur->left,  FALSE );
      int divisor  = roll_expression( cur->right, FALSE );
      check_divisor(divisor);
      if (dividend == INT_MIN && divisor == -1) error("Overflow");
      sum = (int)ceil( (double)dividend / divisor );
      break;
    }
      
    case OP_SELECT: {
      struct ir_node *pool = cur->left;
      int n = pool->left->value;
      int first = cur->right->value;
      if (!n) break;
      int *results = calloc(n, sizeof(*results));
      if (!results) error("Out of memory");
      for (i = 0; i < n; ++i) {
        results[i] = roll_expression(pool->right, FALSE);
      }
      qsort(results, n, sizeof(*results), compare);
      for (i = first; i < first + cur->value; ++i) {
        sum = checked_sum(sum, results[i]);
      }
      free(results);
      break;
    }

    case OP_FILTER:
      for (;;) {
        sum = roll_expression(cur->left, FALSE);
        if (matches_filters(cur->right, sum)) break;
        if (test) error("Fixed test roll cannot satisfy filters");
      }
      break;

    default :
      
      fprintf(stderr, "Implementation error: unknown IR node with code %i\n", cur->op);
      exit(EXIT_FAILURE);
      
    }

    return_value = checked_sum( return_value, sum);
    if (print == TRUE) {
      printf("%i\n", sum);
    }
    
    cur = cur->next;
    
  }

  return return_value;
  
}

#ifdef DEBUG

void print_node( struct ir_node * node) {

  switch (node->op) {
  case OP_NUMBER: printf("number (%i)", node->value); break;      
  case OP_DICE:   printf("dice"); break;
  case OP_SIGNED: printf("signed%s", node->value ? "!" : ""); break;
  case OP_EXPLODE: printf("explode"); break;
  case OP_PLUS:   printf("+"); break;
  case OP_MINUS:  printf("-"); break;
  case OP_TIMES:  printf("*"); break;
  case OP_DIV:    printf("/"); break;
  case OP_SELECT: printf("keep %i", node->value); break;
  case OP_FILTER: printf("filter"); break;
  case OP_GT:     printf(">"); break;
  case OP_GE:     printf(">="); break;
  case OP_LT:     printf("<"); break;
  case OP_LE:     printf("<="); break;
  case OP_NE:     printf("!="); break;
  case OP_REP:    printf("rep"); break;
  default :       printf("unknown node"); break;
  }
  
}

void print_tree( char * prefix, struct ir_node * node, int indent) {

  int i;
  
  printf("[%s] ", prefix);

  for (i = 0; i < indent; i++) {
    printf("  ");
  }

  print_node(node);

  printf("\n");

  if (node->left != NULL) {
    print_tree(prefix, node->left, indent+1);
  }

  if (node->right != NULL) {
    print_tree(prefix, node->right, indent+1);
  }
  
}
#endif
