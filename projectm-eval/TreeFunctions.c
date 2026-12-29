/**
 * @file TreeFunctions.c
 * @brief Implements all intrinsic projectM-EvalLib functions and helpers.
 */
#include "TreeFunctions.h"

#include "MemoryBuffer.h"

#include <math.h>
#include <assert.h>
#include <stddef.h>
#include <stdint.h>

#if PRJM_F_SIZE == 4
typedef int32_t PRJM_EVAL_I;
#else
typedef int64_t PRJM_EVAL_I;
#endif
/**
 * @brief projectM-EvalLib intrinsic Function table.
 * Contains all predefined functions and information about their invocation. Most functions beginning
 * with _ are not really required because they're internals of ns-eel2, but as they can be used in
 * Milkdrop, we also allow expressions to call them directly.
 */
static prjm_eval_function_def_t intrinsic_function_table[] = {
    /* Special intrinsic functions. Cannot be used via expression syntax. */
    { "/*const*/", prjm_eval_func_const,            0, true,  false, prjm_eval_value_func_const },
    { "/*var*/",   prjm_eval_func_var,              0, false, false, prjm_eval_value_func_var },
    { "/*list*/",  prjm_eval_func_execute_list,     1, true,  false, NULL },
    { "/*or*/",    prjm_eval_func_bitwise_or,       2, true,  false, NULL },
    { "/*and*/",   prjm_eval_func_bitwise_and,      2, true,  false, NULL },

    { "if",        prjm_eval_func_if,               3, true,  false, prjm_eval_value_func_if },
    { "_if",       prjm_eval_func_if,               3, true,  false, prjm_eval_value_func_if },
    { "_and",      prjm_eval_func_boolean_and_op,   2, true,  false, prjm_eval_value_func_boolean_and_op },
    { "_or",       prjm_eval_func_boolean_or_op,    2, true,  false, prjm_eval_value_func_boolean_or_op },
    { "loop",      prjm_eval_func_execute_loop,     2, true,  false, NULL },
    { "while",     prjm_eval_func_execute_while,    1, true,  false, NULL },

    { "_not",      prjm_eval_func_bnot,             1, true,  false, prjm_eval_value_func_bnot },
    { "bnot",      prjm_eval_func_bnot,             1, true,  false, prjm_eval_value_func_bnot },
    { "_equal",    prjm_eval_func_equal,            2, true,  false, prjm_eval_value_func_equal },
    { "equal",     prjm_eval_func_equal,            2, true,  false, prjm_eval_value_func_equal },
    { "_noteq",    prjm_eval_func_notequal,         2, true,  false, prjm_eval_value_func_notequal },
    { "_below",    prjm_eval_func_below,            2, true,  false, prjm_eval_value_func_below },
    { "below",     prjm_eval_func_below,            2, true,  false, prjm_eval_value_func_below },
    { "_above",    prjm_eval_func_above,            2, true,  false, prjm_eval_value_func_above },
    { "above",     prjm_eval_func_above,            2, true,  false, prjm_eval_value_func_above },
    { "_beleq",    prjm_eval_func_beloweq,          2, true,  false, prjm_eval_value_func_beloweq },
    { "_aboeq",    prjm_eval_func_aboveeq,          2, true,  false, prjm_eval_value_func_aboveeq },

    { "_set",      prjm_eval_func_set,              2, false, true, NULL },
    { "assign",    prjm_eval_func_set,              2, false, true, NULL },
    { "_add",      prjm_eval_func_add,              2, true,  false, prjm_eval_value_func_add },
    { "_sub",      prjm_eval_func_sub,              2, true,  false, prjm_eval_value_func_sub },
    { "_mul",      prjm_eval_func_mul,              2, true,  false, prjm_eval_value_func_mul },
    { "_div",      prjm_eval_func_div,              2, true,  false, prjm_eval_value_func_div },
    { "_mod",      prjm_eval_func_mod,              2, true,  false, prjm_eval_value_func_mod },
    { "_mulop",    prjm_eval_func_mul_op,           2, false, true, NULL },
    { "_divop",    prjm_eval_func_div_op,           2, false, true, NULL },
    { "_orop",     prjm_eval_func_bitwise_or_op,    2, false, true, NULL },
    { "_andop",    prjm_eval_func_bitwise_and_op,   2, false, true, NULL },
    { "_addop",    prjm_eval_func_add_op,           2, false, true, NULL },
    { "_subop",    prjm_eval_func_sub_op,           2, false, true, NULL },
    { "_modop",    prjm_eval_func_mod_op,           2, false, true, NULL },

    { "sin",       prjm_eval_func_sin,              1, true,  false, prjm_eval_value_func_sin },
    { "cos",       prjm_eval_func_cos,              1, true,  false, prjm_eval_value_func_cos },
    { "tan",       prjm_eval_func_tan,              1, true,  false, prjm_eval_value_func_tan },
    { "asin",      prjm_eval_func_asin,             1, true,  false, prjm_eval_value_func_asin },
    { "acos",      prjm_eval_func_acos,             1, true,  false, prjm_eval_value_func_acos },
    { "atan",      prjm_eval_func_atan,             1, true,  false, prjm_eval_value_func_atan },
    { "atan2",     prjm_eval_func_atan2,            2, true,  false, prjm_eval_value_func_atan2 },
    { "sqr",       prjm_eval_func_sqr,              1, true,  false, prjm_eval_value_func_sqr },
    { "sqrt",      prjm_eval_func_sqrt,             1, true,  false, prjm_eval_value_func_sqrt },
    { "pow",       prjm_eval_func_pow,              2, true,  false, prjm_eval_value_func_pow },
    { "_powop",    prjm_eval_func_pow_op,           2, false, true, NULL },
    { "exp",       prjm_eval_func_exp,              1, true,  false, prjm_eval_value_func_exp },
    { "_neg",      prjm_eval_func_neg,              1, true,  false, prjm_eval_value_func_neg },

    { "log",       prjm_eval_func_log,              1, true,  false, prjm_eval_value_func_log },
    { "log10",     prjm_eval_func_log10,            1, true,  false, prjm_eval_value_func_log10 },
    { "abs",       prjm_eval_func_abs,              1, true,  false, prjm_eval_value_func_abs },
    { "min",       prjm_eval_func_min,              2, true,  false, prjm_eval_value_func_min },
    { "max",       prjm_eval_func_max,              2, true,  false, prjm_eval_value_func_max },
    { "sign",      prjm_eval_func_sign,             1, true,  false, prjm_eval_value_func_sign },
    { "rand",      prjm_eval_func_rand,             1, false, false, NULL },
    { "floor",     prjm_eval_func_floor,            1, true,  false, prjm_eval_value_func_floor },
    { "int",       prjm_eval_func_floor,            1, true,  false, prjm_eval_value_func_floor },
    { "ceil",      prjm_eval_func_ceil,             1, true,  false, prjm_eval_value_func_ceil },
    { "invsqrt",   prjm_eval_func_invsqrt,          1, true,  false, NULL },
    { "sigmoid",   prjm_eval_func_sigmoid,          2, true,  false, NULL },

    { "band",      prjm_eval_func_boolean_and_func, 2, true,  false, prjm_eval_value_func_boolean_and_func },
    { "bor",       prjm_eval_func_boolean_or_func,  2, true,  false, prjm_eval_value_func_boolean_or_func },

    { "exec2",     prjm_eval_func_exec2,            2, true,  false, NULL },
    { "exec3",     prjm_eval_func_exec3,            3, true,  false, NULL },
    { "_mem",      prjm_eval_func_mem,              1, false, true, NULL },
    { "megabuf",   prjm_eval_func_mem,              1, false, true, NULL },
    { "_gmem",     prjm_eval_func_mem,              1, false, true, NULL },
    { "gmegabuf",  prjm_eval_func_mem,              1, false, true, NULL },
    { "freembuf",  prjm_eval_func_freembuf,         1, false, true, NULL },
    { "memcpy",    prjm_eval_func_memcpy,           3, false, true, NULL },
    { "memset",    prjm_eval_func_memset,           3, false, true, NULL }
};


/* Helper functions and defines */
#define assert_valid_ctx() \
        assert(ctx); \
        assert(ret_val); \
        assert(*ret_val); \
        assert(ctx->func)

/* Allowed error for float/double comparisons to exact values */
#define COMPARE_CLOSEFACTOR ((PRJM_EVAL_F)0.00001)

/* Maximum number of loop iterations */
#define MAX_LOOP_COUNT 1048576

/**
 * Invokes the expression function of the indexed argument
 */
#define invoke_arg(argnum, retval) \
    assert(ctx->args[argnum]);    \
    ctx->args[argnum]->func(ctx->args[argnum], retval)

/**
 * Assigns the value as a constant PRJM_F return value.
 * @param value The expression or value to assign. Must evaluate to PRJM_F.
 */
#define assign_ret_val(value) \
    (**ret_val) = value

/**
 * Assigns the value as a constant PRJM_F return value.
 * @param ref The reference pointer to assign. Must evaluate to PRJM_F*.
 */
#define assign_ret_ref(ref) \
    (*ret_val) = ref

/**
 * @brief Evaluates a node and returns the result by value.
 * Passing results in registers is a lot faster than writing them to memory via the by-reference
 * functions, so this should be used if the argument is only read.
 */
static inline PRJM_EVAL_F prjm_eval_node_value(prjm_eval_exptreenode_t* node)
{
    assert(node);

    if (node->value_func)
    {
        return node->value_func(node);
    }

    PRJM_EVAL_F value = .0;
    PRJM_EVAL_F* value_ptr = &value;
    node->func(node, &value_ptr);
    return *value_ptr;
}

/**
 * Evaluates the indexed argument and returns its value.
 */
#define arg_value(argnum) prjm_eval_node_value(ctx->args[argnum])

/**
 * Defines the by-reference and by-value variants of a function which calculates its result from
 * the value of a single argument, "val".
 */
#define define_unary_function(name, result) \
    prjm_eval_function_decl(name) \
    { \
        assert_valid_ctx(); \
        const PRJM_EVAL_F val = arg_value(0); \
        assign_ret_val(result); \
    } \
    prjm_eval_value_function_decl(name) \
    { \
        const PRJM_EVAL_F val = arg_value(0); \
        return result; \
    }

/**
 * Defines the by-reference and by-value variants of a function which calculates its result from
 * the values of two arguments, "val1" and "val2".
 *
 * The by-reference variant reads the first value after evaluating the second argument. If that one
 * changes a variable used as the first argument, as in "x + (x = 5)", the new value is used. The
 * by-value variant would use the old one, so the compiler doesn't use it for such expressions.
 */
#define define_binary_function(name, result) \
    prjm_eval_function_decl(name) \
    { \
        assert_valid_ctx(); \
        PRJM_EVAL_F val1_temp = .0; \
        PRJM_EVAL_F* val1_ptr = &val1_temp; \
        invoke_arg(0, &val1_ptr); \
        const PRJM_EVAL_F val2 = arg_value(1); \
        const PRJM_EVAL_F val1 = *val1_ptr; \
        assign_ret_val(result); \
    } \
    prjm_eval_value_function_decl(name) \
    { \
        const PRJM_EVAL_F val1 = arg_value(0); \
        const PRJM_EVAL_F val2 = arg_value(1); \
        return result; \
    }

static inline PRJM_EVAL_F calculate_mod(PRJM_EVAL_F val1, PRJM_EVAL_F val2)
{
    const PRJM_EVAL_I divisor = (PRJM_EVAL_I) val2;

    /* Dividing by 0 returns 0 in Milkdrop. The remainder of a division by -1 is always 0, but calculating it with the
     * smallest integer crashes on x86. NaN, infinity and values out of range are converted to this integer. */
    if (divisor == 0 || divisor == -1)
    {
        return .0;
    }

    return (PRJM_EVAL_F) ((PRJM_EVAL_I) val1 % divisor);
}

static inline PRJM_EVAL_F calculate_pow(PRJM_EVAL_F val1, PRJM_EVAL_F val2)
{
    if (fabs(val1) < COMPARE_CLOSEFACTOR && val2 < 0)
    {
        return .0;
    }

    const PRJM_EVAL_F result = pow(val1, val2);
    return isnan(result) ? .0 : result;
}

/* Used in genrand_int32 */
#define N 624
#define M 397
#define MATRIX_A 0x9908b0dfUL   /* constant vector a */
#define UPPER_MASK 0x80000000UL /* most significant w-r bits */
#define LOWER_MASK 0x7fffffffUL /* least significant r bits */

void prjm_eval_intrinsic_functions(prjm_eval_intrinsic_function_list_ptr list, uint32_t* count)
{
    *count = sizeof(intrinsic_function_table) / sizeof(prjm_eval_function_def_t);
    *list = intrinsic_function_table;
}

/* This is Milkdrop's original rand() implementation. */
static uint32_t prjm_eval_genrand_int32(void)
{
    uint32_t y;
    static uint32_t mag01[2] = { 0x0UL, MATRIX_A };
    /* mag01[x] = x * MATRIX_A  for x=0,1 */

    static uint32_t mt[N]; /* the array for the state vector  */
    static int32_t mti; /* mti==N+1 means mt[N] is not initialized */


    if (!mti)
    {
        uint32_t s = 0x4141f00d; // Initial Mersenne Twister seed
        mt[0] = s & 0xffffffffUL;
        for (mti = 1; mti < N; mti++)
        {
            mt[mti] =
                (1812433253UL * (mt[mti - 1] ^ (mt[mti - 1] >> 30)) + mti);

            /* See Knuth TAOCP Vol2. 3rd Ed. P.106 for multiplier. */
            /* In the previous versions, MSBs of the seed affect   */
            /* only MSBs of the array mt[].                        */
            /* 2002/01/09 modified by Makoto Matsumoto             */
            mt[mti] &= 0xffffffffUL;
            /* for >32 bit machines */
        }
    }

    if (mti >= N)
    { /* generate N words at one time */
        int32_t kk;

        for (kk = 0; kk < N - M; kk++)
        {
            y = (mt[kk] & UPPER_MASK) | (mt[kk + 1] & LOWER_MASK);
            mt[kk] = mt[kk + M] ^ (y >> 1) ^ mag01[y & 0x1UL];
        }
        for (; kk < N - 1; kk++)
        {
            y = (mt[kk] & UPPER_MASK) | (mt[kk + 1] & LOWER_MASK);
            mt[kk] = mt[kk + (M - N)] ^ (y >> 1) ^ mag01[y & 0x1UL];
        }
        y = (mt[N - 1] & UPPER_MASK) | (mt[0] & LOWER_MASK);
        mt[N - 1] = mt[M - 1] ^ (y >> 1) ^ mag01[y & 0x1UL];

        mti = 0;
    }

    y = mt[mti++];

    /* Tempering */
    y ^= (y >> 11);
    y ^= (y << 7) & 0x9d2c5680UL;
    y ^= (y << 15) & 0xefc60000UL;
    y ^= (y >> 18);

    return y;
}

/* Variable and constant access */
prjm_eval_function_decl(const)
{
    assert_valid_ctx();

    assign_ret_val(ctx->value);
}

prjm_eval_value_function_decl(const)
{
    return ctx->value;
}

prjm_eval_function_decl(var)
{
    assert_valid_ctx();
    assert(ctx->var);

    assign_ret_ref(ctx->var);
}

prjm_eval_value_function_decl(var)
{
    assert(ctx->var);

    return *ctx->var;
}


/* Execution control structures */
prjm_eval_function_decl(execute_list)
{
    assert_valid_ctx();
    assert(ctx->list);

    ctx->value = .0;
    PRJM_EVAL_F* value_ptr = &ctx->value;
    prjm_eval_exptreenode_list_item_t* item = ctx->list;
    while (item)
    {
        assert(item->expr);
        assert(item->expr->func);

        ctx->value = .0;
        value_ptr = &ctx->value;
        item->expr->func(item->expr, &value_ptr);
        item = item->next;
    }

    assign_ret_ref(value_ptr);
}

prjm_eval_function_decl(execute_loop)
{
    assert_valid_ctx();

    ctx->value = .0;
    PRJM_EVAL_F* value_ptr = &ctx->value;
    invoke_arg(0, &value_ptr);

    PRJM_EVAL_I loop_count_int = (PRJM_EVAL_I) (*value_ptr);
    /* Limit execution count */
    if (loop_count_int > MAX_LOOP_COUNT)
    {
        loop_count_int = MAX_LOOP_COUNT;
    }

    for (PRJM_EVAL_I i = 0; i < loop_count_int; i++)
    {
        ctx->value = .0;
        value_ptr = &ctx->value;
        invoke_arg(1, &value_ptr);
    }

    assign_ret_ref(value_ptr);
}

prjm_eval_function_decl(execute_while)
{
    assert_valid_ctx();

    ctx->value = .0;
    PRJM_EVAL_F* value_ptr = &ctx->value;
    PRJM_EVAL_I loop_count_int = MAX_LOOP_COUNT;
    do
    {
        /* The last iteration may have returned a reference to a variable, which must not be overwritten. */
        value_ptr = &ctx->value;
        invoke_arg(0, &value_ptr);
    } while (fabs(*value_ptr) > COMPARE_CLOSEFACTOR && --loop_count_int);

    assign_ret_ref(value_ptr);
}

prjm_eval_function_decl(if)
{
    assert_valid_ctx();

    PRJM_EVAL_F* if_arg = &ctx->value;

    invoke_arg(0, &if_arg);

    if ((*if_arg) != 0)
    {
        invoke_arg(1, ret_val);
        return;
    }
    invoke_arg(2, ret_val);
}

prjm_eval_value_function_decl(if)
{
    return arg_value(0) != 0 ? arg_value(1) : arg_value(2);
}

prjm_eval_function_decl(exec2)
{
    assert_valid_ctx();

    ctx->value = .0;
    PRJM_EVAL_F* value_ptr = &ctx->value;

    invoke_arg(0, &value_ptr);
    invoke_arg(1, ret_val);
}

prjm_eval_function_decl(exec3)
{
    assert_valid_ctx();

    ctx->value = .0;
    PRJM_EVAL_F* value_ptr = &ctx->value;

    invoke_arg(0, &value_ptr);

    /* The first argument may have returned a reference to a variable, which must not be overwritten. */
    value_ptr = &ctx->value;
    invoke_arg(1, &value_ptr);

    invoke_arg(2, ret_val);
}

prjm_eval_function_decl(set)
{
    assert_valid_ctx();

    invoke_arg(0, ret_val);

    assign_ret_val(arg_value(1));
}


/* Memory access functions */
prjm_eval_function_decl(mem)
{
    assert_valid_ctx();
    assert(ctx->memory_buffer);

    ctx->value = .0;
    PRJM_EVAL_F* index_ptr = &ctx->value;
    invoke_arg(0, &index_ptr);

    // Add 0.0001 to avoid using the wrong index due to tiny float rounding errors.
    PRJM_EVAL_F* mem_addr = prjm_eval_memory_allocate(ctx->memory_buffer, (int32_t) (*index_ptr + 0.0001));
    if (mem_addr)
    {
        assign_ret_ref(mem_addr);
        return;
    }

    assign_ret_val(.0);
}

prjm_eval_function_decl(freembuf)
{
    assert_valid_ctx();
    assert(ctx->memory_buffer);

    invoke_arg(0, ret_val);

    // Add 0.0001 to avoid using the wrong index due to tiny float rounding errors.
    prjm_eval_memory_free_block(ctx->memory_buffer, (int32_t) (**ret_val + 0.0001));
}

prjm_eval_function_decl(memcpy)
{
    assert_valid_ctx();

    ctx->value = .0;
    PRJM_EVAL_F src_index = .0;
    PRJM_EVAL_F count = .0;
    PRJM_EVAL_F* dest_index_ptr = &ctx->value;
    PRJM_EVAL_F* src_index_ptr = &src_index;
    PRJM_EVAL_F* count_ptr = &count;

    invoke_arg(0, &dest_index_ptr);
    invoke_arg(1, &src_index_ptr);
    invoke_arg(2, &count_ptr);

    assign_ret_ref(prjm_eval_memory_copy(ctx->memory_buffer, dest_index_ptr, src_index_ptr, count_ptr));
}

prjm_eval_function_decl(memset)
{
    assert_valid_ctx();

    ctx->value = .0;
    PRJM_EVAL_F value = .0;
    PRJM_EVAL_F count = .0;
    PRJM_EVAL_F* dest_index_ptr = &ctx->value;
    PRJM_EVAL_F* value_ptr = &value;
    PRJM_EVAL_F* count_ptr = &count;

    invoke_arg(0, &dest_index_ptr);
    invoke_arg(1, &value_ptr);
    invoke_arg(2, &count_ptr);

    assign_ret_ref(prjm_eval_memory_set(ctx->memory_buffer, dest_index_ptr, value_ptr, count_ptr));
}



/* Operators */

define_unary_function(bnot, fabs(val) < COMPARE_CLOSEFACTOR ? 1.0 : 0.0)

define_binary_function(equal, fabs(val1 - val2) < COMPARE_CLOSEFACTOR ? 1.0 : 0.0)

define_binary_function(notequal, fabs(val1 - val2) > COMPARE_CLOSEFACTOR ? 1.0 : 0.0)

define_binary_function(below, val1 < val2 ? 1.0 : 0.0)

define_binary_function(above, val1 > val2 ? 1.0 : 0.0)

define_binary_function(beloweq, val1 <= val2 ? 1.0 : 0.0)

define_binary_function(aboveeq, val1 >= val2 ? 1.0 : 0.0)

define_binary_function(add, val1 + val2)

define_binary_function(sub, val1 - val2)

define_binary_function(mul, val1 * val2)

define_binary_function(div, fabs(val2) < COMPARE_CLOSEFACTOR ? 0.0 : val1 / val2)

define_binary_function(mod, calculate_mod(val1, val2))

prjm_eval_function_decl(boolean_and_op)
{
    assert_valid_ctx();

    PRJM_EVAL_F val1 = .0;
    PRJM_EVAL_F* val1_ptr = &val1;
    PRJM_EVAL_F val2 = .0;
    PRJM_EVAL_F* val2_ptr = &val2;

    /*
     * The && operator differs from the "band" function as it only evaluates the second
     * argument if the first one is non-zero.
     */
    invoke_arg(0, &val1_ptr);

    if (fabs(*val1_ptr) > COMPARE_CLOSEFACTOR)
    {
        invoke_arg(1, &val2_ptr);

        assign_ret_val(fabs(*val2_ptr) > COMPARE_CLOSEFACTOR ? 1.0 : 0.0);
    }
    else
    {
        assign_ret_val(0.0);
    }
}

prjm_eval_value_function_decl(boolean_and_op)
{
    return fabs(arg_value(0)) > COMPARE_CLOSEFACTOR && fabs(arg_value(1)) > COMPARE_CLOSEFACTOR ? 1.0 : 0.0;
}

prjm_eval_function_decl(boolean_or_op)
{
    assert_valid_ctx();

    PRJM_EVAL_F val1 = .0;
    PRJM_EVAL_F* val1_ptr = &val1;
    PRJM_EVAL_F val2 = .0;
    PRJM_EVAL_F* val2_ptr = &val2;

    /*
     * The || operator differs from the "bor" function as it only evaluates the second
     * argument if the first one is zero.
     */
    invoke_arg(0, &val1_ptr);

    if (fabs(*val1_ptr) < COMPARE_CLOSEFACTOR)
    {
        invoke_arg(1, &val2_ptr);

        assign_ret_val(fabs(*val2_ptr) > COMPARE_CLOSEFACTOR ? 1.0 : 0.0);
    }
    else
    {
        assign_ret_val(1.0);
    }
}

prjm_eval_value_function_decl(boolean_or_op)
{
    /* Not written as "> COMPARE_CLOSEFACTOR", as NaN counts as true in the first argument. */
    return !(fabs(arg_value(0)) < COMPARE_CLOSEFACTOR) || fabs(arg_value(1)) > COMPARE_CLOSEFACTOR ? 1.0 : 0.0;
}

/* This function also uses the larger close factor! */
define_binary_function(boolean_and_func, fabs(val1) > COMPARE_CLOSEFACTOR && fabs(val2) > COMPARE_CLOSEFACTOR ? 1.0 : 0.0)

/* This function also uses the larger close factor! */
define_binary_function(boolean_or_func, fabs(val1) > COMPARE_CLOSEFACTOR || fabs(val2) > COMPARE_CLOSEFACTOR ? 1.0 : 0.0)

define_unary_function(neg, -val)

prjm_eval_function_decl(add_op)
{
    assert_valid_ctx();

    invoke_arg(0, ret_val);
    const PRJM_EVAL_F val2 = arg_value(1);

    assign_ret_val(**ret_val + val2);
}

prjm_eval_function_decl(sub_op)
{
    assert_valid_ctx();

    invoke_arg(0, ret_val);
    const PRJM_EVAL_F val2 = arg_value(1);

    assign_ret_val(**ret_val - val2);
}

prjm_eval_function_decl(mul_op)
{
    assert_valid_ctx();

    invoke_arg(0, ret_val);
    const PRJM_EVAL_F val2 = arg_value(1);

    assign_ret_val(**ret_val * val2);
}

prjm_eval_function_decl(div_op)
{
    assert_valid_ctx();

    invoke_arg(0, ret_val);
    const PRJM_EVAL_F val2 = arg_value(1);

    if(fabs(val2) < COMPARE_CLOSEFACTOR)
    {
        assign_ret_val(0.0);
        return;
    }

    assign_ret_val(**ret_val / val2);
}

prjm_eval_function_decl(bitwise_or_op)
{
    assert_valid_ctx();

    invoke_arg(0, ret_val);
    const PRJM_EVAL_F val2 = arg_value(1);

    assign_ret_val((PRJM_EVAL_F) ((PRJM_EVAL_I)(**ret_val) | (PRJM_EVAL_I)(val2)));
}

prjm_eval_function_decl(bitwise_or)
{
    assert_valid_ctx();

    PRJM_EVAL_F val1 = .0;
    PRJM_EVAL_F* val1_ptr = &val1;
    PRJM_EVAL_F val2 = .0;
    PRJM_EVAL_F* val2_ptr = &val2;

    invoke_arg(0, &val1_ptr);
    invoke_arg(1, &val2_ptr);

    assign_ret_val((PRJM_EVAL_F) ((PRJM_EVAL_I)(*val1_ptr) | (PRJM_EVAL_I)(*val2_ptr)));
}

prjm_eval_function_decl(bitwise_and_op)
{
    assert_valid_ctx();

    invoke_arg(0, ret_val);
    const PRJM_EVAL_F val2 = arg_value(1);

    assign_ret_val((PRJM_EVAL_F) ((PRJM_EVAL_I)(**ret_val) & (PRJM_EVAL_I)(val2)));
}

prjm_eval_function_decl(bitwise_and)
{
    assert_valid_ctx();

    PRJM_EVAL_F val1 = .0;
    PRJM_EVAL_F* val1_ptr = &val1;
    PRJM_EVAL_F val2 = .0;
    PRJM_EVAL_F* val2_ptr = &val2;

    invoke_arg(0, &val1_ptr);
    invoke_arg(1, &val2_ptr);

    assign_ret_val((PRJM_EVAL_F) ((PRJM_EVAL_I)(*val1_ptr) & (PRJM_EVAL_I)(*val2_ptr)));
}

prjm_eval_function_decl(mod_op)
{
    assert_valid_ctx();

    invoke_arg(0, ret_val);
    const PRJM_EVAL_F val2 = arg_value(1);

    assign_ret_val(calculate_mod(**ret_val, val2));
}

prjm_eval_function_decl(pow_op)
{
    assert_valid_ctx();

    invoke_arg(0, ret_val);
    const PRJM_EVAL_F val2 = arg_value(1);

    assign_ret_val(calculate_pow(**ret_val, val2));
}


/* Math functions */
define_unary_function(sin, sin(val))

define_unary_function(cos, cos(val))

define_unary_function(tan, tan(val))

define_unary_function(asin, val < -1.0 || val > 1.0 ? .0 : asin(val))

define_unary_function(acos, val < -1.0 || val > 1.0 ? .0 : acos(val))

define_unary_function(atan, atan(val))

define_binary_function(atan2, atan2(val1, val2))

define_unary_function(sqrt, sqrt(fabs(val)))

define_binary_function(pow, calculate_pow(val1, val2))

define_unary_function(exp, exp(val))

define_unary_function(log, val <= 0.0 ? .0 : log(val))

define_unary_function(log10, val <= 0.0 ? .0 : log10(val))

define_unary_function(floor, floor(val))

define_unary_function(ceil, ceil(val))

prjm_eval_function_decl(sigmoid)
{
    assert_valid_ctx();

    PRJM_EVAL_F math_arg1 = .0;
    PRJM_EVAL_F math_arg2 = .0;
    PRJM_EVAL_F* math_arg1_ptr = &math_arg1;
    PRJM_EVAL_F* math_arg2_ptr = &math_arg2;

    invoke_arg(0, &math_arg1_ptr);
    invoke_arg(1, &math_arg2_ptr);

    double t = (1 + exp((double) -(*math_arg1_ptr) * (*math_arg2_ptr)));
    assign_ret_val((PRJM_EVAL_F) (fabs(t) > COMPARE_CLOSEFACTOR ? 1.0 / t : .0));
}

define_unary_function(sqr, val * val)

define_unary_function(abs, fabs(val))

define_binary_function(min, val1 < val2 ? val1 : val2)

define_binary_function(max, val1 > val2 ? val1 : val2)

define_unary_function(sign, val == 0 ? .0 : (val < .0 ? -1. : 1.))

prjm_eval_function_decl(rand)
{
    assert_valid_ctx();

    ctx->value = .0;
    PRJM_EVAL_F* value_ptr = &ctx->value;

    invoke_arg(0, &value_ptr);

    PRJM_EVAL_F rand_max = floor(*value_ptr);
    if (rand_max < 1.)
    {
        rand_max = 1.;
    }

    assign_ret_val((PRJM_EVAL_F) (prjm_eval_genrand_int32() * (1.0 / (double) 0xFFFFFFFF) * rand_max));
}

prjm_eval_function_decl(invsqrt)
{
    assert_valid_ctx();

    /*
     * Using fast inverse square root implementation here, same as Milkdrop, except supporting doubles.
     * See https://en.wikipedia.org/wiki/Fast_inverse_square_root
     */
#if PRJM_F_SIZE == 4
#define INVSQRT_MAGIC_NUMBER 0x5f3759df
#define INVSQRT_INT uint32_t
#else
#define INVSQRT_MAGIC_NUMBER 0x5fe6eb50c7b537a9
#define INVSQRT_INT uint64_t
#endif

    union
    {
        PRJM_EVAL_F PRJM_F_val;
        INVSQRT_INT int_val;
    } type_conv;

    static const PRJM_EVAL_F three_halfs = 1.5;
    static const PRJM_EVAL_F one_half = .5;


    ctx->value = .0;
    PRJM_EVAL_F* value_ptr = &ctx->value;

    invoke_arg(0, &value_ptr);

    PRJM_EVAL_F num2 = (*value_ptr) * one_half;
    type_conv.PRJM_F_val = (*value_ptr);
    type_conv.int_val = INVSQRT_MAGIC_NUMBER - (type_conv.int_val >> 1);
    type_conv.PRJM_F_val = type_conv.PRJM_F_val * (three_halfs - (num2 * type_conv.PRJM_F_val * type_conv.PRJM_F_val));

    assign_ret_val(isnan(type_conv.PRJM_F_val) ? 0 : (type_conv.PRJM_F_val));
}
