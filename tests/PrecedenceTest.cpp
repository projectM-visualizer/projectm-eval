#include "PrecedenceTest.hpp"

void PrecedenceTest::SetUp()
{
    m_globalMemory = projectm_eval_memory_buffer_create();
    m_context = projectm_eval_context_create(m_globalMemory, &m_globalRegisters);
}

void PrecedenceTest::TearDown()
{
    projectm_eval_context_destroy(m_context);
    projectm_eval_memory_buffer_destroy(m_globalMemory);
    memset(&m_globalRegisters, 0, sizeof(m_globalRegisters));
}

TEST_F(PrecedenceTest, DivisionMultiplication)
{
    auto code1 = projectm_eval_code_compile(m_context, "3.0 * 2.0 / 5.0 * 7.0;");
    auto code2 = projectm_eval_code_compile(m_context, "2.0 / 5.0 * 3.0 * 7.0;");
    auto code3 = projectm_eval_code_compile(m_context, "3.0 * 7.0 * 2.0 / 5.0;");

    auto ret1 = projectm_eval_code_execute(code1);
    auto ret2 = projectm_eval_code_execute(code2);
    auto ret3 = projectm_eval_code_execute(code3);

    projectm_eval_code_destroy(code1);
    projectm_eval_code_destroy(code2);
    projectm_eval_code_destroy(code3);

    ASSERT_FLOAT_EQ(ret1, 8.4);
    ASSERT_FLOAT_EQ(ret1, ret2);
    ASSERT_FLOAT_EQ(ret2, ret3);
    ASSERT_FLOAT_EQ(ret1, ret3);

}

TEST_F(PrecedenceTest, MultiplicationModulo)
{
    auto code1 = projectm_eval_code_compile(m_context, "3.0 * 2.0 % 5.0 * 7.0;");
    auto code2 = projectm_eval_code_compile(m_context, "2.0 % 5.0 * 3.0 * 7.0;");
    auto code3 = projectm_eval_code_compile(m_context, "3.0 * 7.0 * 2.0 % 5.0;");

    auto ret1 = projectm_eval_code_execute(code1);
    auto ret2 = projectm_eval_code_execute(code2);
    auto ret3 = projectm_eval_code_execute(code3);

    projectm_eval_code_destroy(code1);
    projectm_eval_code_destroy(code2);
    projectm_eval_code_destroy(code3);

    ASSERT_FLOAT_EQ(ret1, 42.0);
    ASSERT_FLOAT_EQ(ret1, ret2);
    ASSERT_FLOAT_EQ(ret2, ret3);
    ASSERT_FLOAT_EQ(ret1, ret3);
}

TEST_F(PrecedenceTest, ArgumentChangesPreviousArgument)
{
    // Variables are passed by reference, so a value assigned in a later argument is also used for the earlier one.
    const std::pair<const char*, double> tests[] = {
        {"x + (x = 5)", 10.0},
        {"x * (x = 5; 2)", 10.0},
        {"x - (x += 2)", 0.0},
        {"max(x, sin(x = 5))", 5.0},
        {"pow(x, if(x = 3, 2, 0))", 9.0},
        {"atan2(x, (x = 0; 1))", 0.0},
        {"(x + 1) * (x = 5)", 10.0}, // A calculated value isn't a reference.
        {"(x = 5) + x", 10.0},
        {"megabuf(0) + (megabuf(0) = 5)", 10.0}};

    for (const auto& test : tests)
    {
        // A statement is evaluated by reference, the right side of an assignment by value if possible.
        const std::string expression = test.first;
        for (const auto& program : {"x = 1; megabuf(0) = 1; " + expression + ";",
                                    "x = 1; megabuf(0) = 1; y = " + expression + "; y;"})
        {
            auto code = projectm_eval_code_compile(m_context, program.c_str());
            ASSERT_NE(code, nullptr) << program;
            EXPECT_FLOAT_EQ(projectm_eval_code_execute(code), test.second) << program;
            projectm_eval_code_destroy(code);
        }
    }
}

TEST_F(PrecedenceTest, IgnoredResultsDontChangeVariables)
{
    const std::pair<const char*, double> tests[] = {
        {"x = 1; y = exec3(x, 5, 0); x;", 1.0},
        {"x = 1; y = x + exec3(x, 5, 0); y;", 1.0},
        {"x = 3; n = 0; y = while(if((n += 1) < 3, x, 0)); x;", 3.0}};

    for (const auto& test : tests)
    {
        auto code = projectm_eval_code_compile(m_context, test.first);
        ASSERT_NE(code, nullptr) << test.first;
        EXPECT_FLOAT_EQ(projectm_eval_code_execute(code), test.second) << test.first;
        projectm_eval_code_destroy(code);
    }
}
