#ifndef SGSTATICASSERT_H
#define SGSTATICASSERT_H


#define SG_STATIC_ASSERT_PRIVATE_JOIN(A, B) SG_STATIC_ASSERT_PRIVATE_JOIN_IMPL(A, B)
#define SG_STATIC_ASSERT_PRIVATE_JOIN_IMPL(A, B) A ## B

#ifdef __COUNTER__

#define SG_STATIC_ASSERT(Condition) \
    typedef char SG_STATIC_ASSERT_PRIVATE_JOIN(q_static_assert_result, __COUNTER__) [(Condition) ? 1 : -1];

#else

#define SG_STATIC_ASSERT(Condition) \
    typedef char SG_STATIC_ASSERT_PRIVATE_JOIN(q_static_assert_result, __LINE__) [(Condition) ? 1 : -1];
#endif /* __COUNTER__ */

#define SG_STATIC_ASSERT_X(Condition, Message) SG_STATIC_ASSERT(Condition)

#endif // SGSTATICASSERT_H
