// Copyright © 2025 Victor de Melo
// SPDX-License-Identifier: MIT
// Licensed under the MIT License. See end of this file or LICENSE in the repository for details.
#pragma once

#if defined(_MSVC_LANG)
#  if _MSVC_LANG < 202002L
#    error "PENQ requires C++20 or newer. Please enable /std:c++20 or later in MSVC."
#  endif
#elif defined(__cplusplus)
#  if __cplusplus < 202002L
#    error "PENQ requires C++20 or newer. Please compile with -std=c++20 or later."
#  endif
#else
#  error "Unknown compiler: unable to verify C++ standard level. Ensure C++20 or newer is enabled and disable this check."
#endif


/*! \file PENQ.h
 * \author Victor de Melo
 * \copyright MIT-License - Copyright (c) 2025 Victor de Melo
 * \date 2025
 * \version 0.3.0
 * \brief A single-header library with dataset querying inspired by C#'s LINQ.
*/
/*
 * # PENQ
 * A single-header library with dataset querying inspired by C#'s LINQ.
 *
 * It utilizes the template class PenqDataSet<T> for chaining queries, filters and sorting.
 *
 * Usage Example
 * ------------------------------------
 *      std::vector<int> numbers = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
 *
 *      penq::from(numbers)
 *          .where(PENQ_WHERE(x, x % 2 == 0))
 *          .orderByDescending(PENQ_ORDER_BY_ITSELF())
 *          .forEach(PENQ_FOREACH_I(x,
 *             LOG_INFO("Number[" << i << "]: " << n << "."); // LOG_INFO is NOT INCLUDED in PENQ, it's just a pseudo-function.
 *          }));
 * output:
 * [INFO]: Number[0]: 10.
 * [INFO]: Number[1]: 8.
 * [INFO]: Number[2]: 6.
 * [INFO]: Number[3]: 4.
 * [INFO]: Number[4]: 2.
 *
 * Summary (quick reference)
 * ------------------------------------
 *
 * Macros and constexpr
 *  - PENQ_NAMESPACE            (macro defining the penq namespace, which can be overriden by defining PENQ_NAMESPACE before including <PENQ.h>.)
 *
 *  - PENQ_COMPACT_MODE         (optional macro to enable even more compact mode for the lambda macros. disabled by default, due to not following standard naming conventions)
 *
 *  - penq::MAJOR_VERSION       (the library major version)
 *  - penq::MINOR_VERSION       (the library minor version)
 *  - penq::PATCH_VERSION       (the library patch version)
 *    all of the three complete the versioning system as MAJOR.MINOR.PATCH
 *
 *  - Convenience lambda macros:
 *      PENQ_WHERE(var, eval)                       (used within .where())
 *      PENQ_FOREACH(var, function)                 (used within .forEach())
 *      PENQ_ORDER_BY(field)                        (used within .orderBy(), .orderByDescending(), thenBy(), thenByDescending())
 *      PENQ_ORDER_BY_ITSELF()                      (used within .orderBy(), .orderByDescending(), thenBy(), thenByDescending() to use with sortable classes/types.)
 *      PENQ_SELECT(field)                          (used within .select())
 *      PENQ_SELECT_MULTIPLE(var, ...)              (used within .select() for a std::tuple<> multiple return values)
 *      PENQ_ANY(var, eval)                         (used within .any())
 *      PENQ_ANY_VALUE(value)                       (used within .any())
 *      PENQ_ALL(var, eval)                         (used within .all())
 *      PENQ_ALL_VALUE(value)                       (used within .all())
 *      PENQ_FIND(var, eval)                        (used within .find())
 *      PENQ_FIND_VALUE(value)                      (used within .find())
 *
 * Top-level factory functions (namespace penq)
 *  - penq::from(container)                         (create PenqDataSet from any iterable)
 *  - penq::from(std::vector<T>&&)                  (create PenqDataSet from moving a container)
 *  - penq::from(arrayPtr, size)                    (create PenqDataSet from raw array)
 *  - penq::from(dataSet)                           (copy an existing PenqDataSet, useful for non-materialized copies)
 *
 * penq::PenqDataSet<ValueType T> methods
 *  - Constructors / Factory
 *      PenqDataSet()                                           (default)
 *      PenqDataSet(const Container& container)                 (Any iterable container following the STL conventions)
 *      PenqDataSet(const T* array, std::size_t size)           (from raw array)
 *      static Empty()                                          (returns empty dataset, same as PenqDataSet<T>{} // PenqDataSet<T>())
 *      static Repeated(value, amount)                          (returns a dataset with filled copies of 'value' by amount)
 *
 *  - Filter operations (r-value-qualified)
 *  -- Only call filters before sorting or any materialization.
 *      where(pred) &&                                          (adds a predicate filter)
 *
 *  - Sorting operations (r-value-qualified)
 *  -- Only call sorting after filtering and before any materialization.
 *      orderBy(selector) &&                                    (add a primary sort comparator)
 *      orderByDescending(selector) &&                          (add a primary descending sort comparator)
 *      thenBy(selector) &&                                     (add a subsequent sort comparators, can be used multiple times)
 *      thenByDescending(selector) &&                           (add a subsequent descending sort comparators, can be used multiple times)
 *
*   - Joining & set operations (r-value-qualified)
 *  -- Those operations trigger materialize(). Only call it after filtering/sorting.
 *      join(const PenqDataSet& other) &&                       (akin to (union), joins with another dataset, requires ValueType to be comparable/ordered)
 *      append(const PenqDataSet& other) &&                     (concatenates with another dataset, keeping duplicates)
 *      concat(const PenqDataSet& other) &&                     (alias to append())
 *      intersect(const PenqDataSet& other) &&                  (intersection with another dataset, requires ValueType to be comparable/ordered)
 *      except(const PenqDataSet& other) &&                     (difference with another dataset, requires ValueType to be comparable/ordered)
 *
 *  - Terminal / utility operations
 *  -- Those operations trigger materialize(). Only call it after filtering/sorting.
 *      submit()                          -> std::vector<ValueType>             (apply all filters and sorting, returns the resulting vector)
 *      copy()                            -> std::vector<ValueType>             (alias to submit())
 *      any(pred)                         -> bool                               (checks if any element matches the predicate)
 *      all(pred)                         -> bool                               (checks if all elements match the predicate)
 *      isEmpty()                         -> bool                               (checks if dataset is empty)
 *      count()                           -> std::size_t                        (returns the count of elements in the dataset)
 *      sum()                             -> ValueType                          (returns the sum of elements in the dataset, if ValueType supports is arithmetic)
 *      distinct()                        -> std::vector<ValueType>             (removes duplicates, requires ValueType to be comparable/ordered)
 *      select(selector) &&               -> PenqDataSet<ReturnType>            (returns a new PenqDataSet with elements after filtering and sorting)
 *      select(multiple)                  -> tuple<...>                         (returns a tuple with elements after filtering and sorting)
 *      forEach(action)                   -> void                               (applies action to each element)
 *      find(pred)                        -> std::optional<ValueType>           (finds first element matching predicate, or std::nullopt)
 *      find(value)                       -> std::optional<ValueType>           (finds first element equal to value, or std::nullopt)
 *      first()                           -> std::optional<ValueType>           (first element or std::nullopt)
 *      firstOrDefault(defVal)            -> ValueType                          (finds first element or default constructor T{}, this means it must be trivially_default_constructible or default_constructible)
 *      last()                            -> std::optional<ValueType>           (last element or std::nullopt)
 *      lastOrDefault(defVal)             -> ValueType                          (finds last element or default constructor T{}, this means it must be trivially_default_constructible or default_constructible)
 *      elementAt(index)                  -> std::optional<ValueType>           (element at index or std::nullopt)
 *      elementAtOrDefault(index, defVal) -> ValueType                          (element at index or default constructor T{}, this means it must be trivially_default_constructible or default_constructible)
 *      getRange(startIndex, count)       -> std::vector<ValueType>             (returns a vector with a range of elements starting at startIndex, up to count elements)
 *      skip(count)                       -> std::vector<ValueType>             (returns a vector skipping all elements up to count)
 *      skipWhile(pred)                   -> std::vector<ValueType>             (skips until the first element does not match the predicate, then returns the rest)
 *      isEquals(const PenqDataSet& other)-> bool                               (checks if two datasets are equal in content and order)
 *      isEqualsIgnoreOrder(const PenqDataSet&, bool ignoreDuplicates) -> bool  (checks if two datasets are equal in content, regardless of order. Ignoring duplicates is also possible.)
 *
 * Implementation notes & behaviour highlights
 *  - PenqDataSet<T> stores data in a internal std::vector<T>.
 *    Meaning that, to retrieve values, you will need to copy/move them out of the dataset via a terminal/utility operation.
 *    This enables optimal performance, as it avoids unnecessary copies during filtering and sorting.
 *  - There are rules to follow when querying/mutating datasets:
 *  1. Filters must be added before sorting or any materialization.
 *  2. Sorting must be added after filtering and before any materialization.
 *  3. There must be only one primary sort (orderBy/orderByDescending), but as many secondary sorts (thenBy/thenByDescending) as needed.
 *  4. Therefore, calling thenBy() before orderBy() will throw logic_error.
 *  5. Joining and set operations are materialization methods, but still are rvalue-qualified to allow chaining on temporaries.
 *  6. Materialization is triggered by terminal/utility operations they must ALWAYS be called last.
 *
 *  - Worth noting:
 *  -- Materialization is only triggered when necessary,
 *  if there are no filters or sorts left to do, it won't do anything.
 *  Do not worry on calling multiple joining/set/terminal operations, it'll not waste memory / nor cpu.
 *  -- Many mutating/query-building methods are rvalue-qualified ("&&"). The intention
 *    is chaining on temporaries or moved datasets, e.g. from(vec).where(...).orderBy(...)
 *  -- Several set operations (distinct, join, intersect, except)
 *    requires ValueType to be comparable/ordered.
 */

#ifndef PENQ_NAMESPACE
/*!
 * \def PENQ_NAMESPACE
 *
 * Macro defining the default namespace for PENQ. It can be overriden by defining PENQ_NAMESPACE before including <PENQ.h>.
*/
#  define PENQ_NAMESPACE penq
#endif

#include <cstdint>
#include <cstddef>
#include <numeric>
#include <cmath>
#include <iterator>
#include <vector>
#include <set>
#include <unordered_set>
#include <algorithm>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <optional>
#include <functional>
#include <utility>
#include <tuple>
#include <concepts>
#include <string>

// Internal-use macros.
#define PENQ_ND [[nodiscard]]
#define PENQ_JOIN_SET_FN_DEF(name) static void name(PenqDataSet& a, PenqDataSet& b)

#ifdef _MSC_VER
#  define PENQ_INL   __forceinline
#  define PENQ_NOINL __declspec(noinline)
#else
#  define PENQ_INL inline
#  define PENQ_NOINL
#endif
// End of Internal-use macros.

/*!
 * \def PENQ_WHERE(var, eval)
 * Helper to create a predicate lambda to use with where().
 *
 * Usage: penq::from(vec).where(PENQ_WHERE(x, x.value > 0)).submit();
 *
 * \def PENQ_FOREACH(var, function)
 * Helper to create an action lambda to use with forEach()
 *
 * Usage: penq::from(vec).forEach(PENQ_FOREACH(x, { x.fn() }));
 *
 * \def PENQ_FOREACH_I(var, indexVar, function)
 * Helper to create an action lambda for use with forEach() with index attached.
 *
 * Usage: penq::from(vec).forEach(PENQ_FOREACH_I(x, i, { std::cout << i << ": " << x << std::endl; }));
 *
 * \def PENQ_ORDER_BY(field)
 * Helper to create a selector for orderBy()/orderByDescending()/thenBy()/thenByDescending()
 *
 * Usage: penq::from(vec).orderBy(PENQ_ORDER_BY(it.field)).submit();
 *
 * \def PENQ_ORDER_BY_ITSELF()
 * Helper to create a selector for orderBy()/orderByDescending()/thenBy()/thenByDescending() to use with sortable classes/types.
 *
 * Usage: penq::from(numberVec).orderBy(PENQ_ORDER_BY_ITSELF()).submit();
 *
 * \def PENQ_SELECT(field)
 * Helper to create a selector for select()
 *
 * Usage: penq::from(vec).select(PENQ_SELECT(field)).submit();
 *
 * \def PENQ_SELECT_MULTIPLE(var, ...)
 * Helper selector that returns a tuple from select()
 *
 * Usage: penq::from(vec).select(PENQ_SELECT_MULTIPLE(it, it.field1, it.field2)).submit();
 *
 * \def PENQ_ANY(var, eval)
 * Helper to create a predicate lambda to use with any()
 *
 * Usage: penq::from(vec).any(PENQ_ANY(x, x.value <= 42));
 *
 * \def PENQ_ANY_VALUE(value)
 * Helper to create a predicate lambda for use with any() to check equality with a value.
 *
 * Usage: penq::from(numberVec).any(PENQ_ANY_VALUE(42));
 *
 * \def PENQ_ALL(var, eval)
 * Helper to create a predicate lambda to use with all()
 *
 * Usage: penq::from(vec).all(PENQ_ALL(x, x.value <= 42));
 *
 * \def PENQ_ALL_VALUE(value)
 * Helper to create a predicate lambda for use with all() to check equality with a value.
 *
 * Usage: penq::from(numberVec).all(PENQ_ALL_VALUE(42));
 *
 * \def PENQ_FIND(var, eval)
 * Helper to create a predicate lambda to use with find()
 *
 * Usage: penq::from(vec).find(PENQ_FIND(x, x.value <= 42));
 *
 * \def PENQ_FIND_VALUE(value)
 * Helper to create a predicate lambda to use with find()
 *
 * Usage: penq::from(numberVec).find(PENQ_FIND_VALUE(42));
*/
#define PENQ_WHERE(var, eval) [](const auto& var) { return eval; }
#define PENQ_FOREACH(var, function) [](auto& var) -> void function
#define PENQ_FOREACH_I(var, indexVar, function) [](auto& var, std::size_t indexVar) -> void function
#define PENQ_ORDER_BY(field) [](const auto& x) -> const auto& { return x.field; }
#define PENQ_ORDER_BY_ITSELF() [](const auto& x) -> const auto& { return x; }
#define PENQ_SELECT(field) [](const auto& x) { return x.field; }
#define PENQ_SELECT_MULTIPLE(var, ...) [](const auto& var) { return std::make_tuple(__VA_ARGS__); }
#define PENQ_ANY(var, eval) [](const auto& var) { return eval; }
#define PENQ_ANY_VALUE(value) [](const auto& x) { return x == value; }
#define PENQ_ALL(var, eval) [](const auto& var) { return eval; }
#define PENQ_ALL_VALUE(value) [](const auto& x) { return x == value; }
#define PENQ_FIND(var, eval) [](const auto& var) { return eval; }
#define PENQ_FIND_VALUE(value) value

/*! \defgroup penqCompactMode Penq Compact Mode
 * This mode enables a even more compact syntaxing for PENQ, it's disabled by default for not following the default naming conventions.
 *
 * To enable those macros, define PENQ_COMPACT_MODE before including <PENQ.h>.
 * \{
 */

#if defined(PENQ_COMPACT_MODE) || (defined(DOXYGEN) || defined(__DOXYGEN__))
//! The following macro definitions are enabled for Doxygen or when PENQ_COMPACT_MODE is defined.
/*! \addtogroup penqCompactMode
 * \{
 */

    /*!
     * \def penqWhere(var, eval)
     * Compact mode macro that creates a predicate lambda and a where() call.
     *
     * Usage: penq::from(vec).penqWhere(x, x.value > 0).submit();
     *
     * \def penqForEach(var, function)
     * Compact mode macro that creates an action lambda and a forEach() call.
     *
     * Usage: penq::from(vec).penqForEach(x, { x.fn() }).submit();
     *
     * \def penqForEachI(var, indexVar, function)
     * Compact mode macro that creates an action lambda and a forEachI() call.
     *
     * Usage: penq::from(vec).penqForEachI(x, i, { std::cout << i << ": " << x << std::endl; }).submit();
     *
     * \def penqOrderBy(field)
     * Compact mode macro that creates a order selector and a orderBy() call.
     *
     * Usage: penq::from(vec).penqOrderBy(it.field).submit();
     *
     * \def penqOrderByDescending(field)
     * Compact mode macro that creates a order selector and a orderByDescending() call.
     *
     * Usage: penq::from(vec).penqOrderByDescending(it.field).submit();
     *
     * \def penqOrderByItself()
     * Compact mode macro that creates a order selector from itself and a orderBy() call.
     *
     * Usage: penq::from(numberVec).penqOrderByItself().submit();
     *
     * \def penqOrderByDescendingItself()
     * Compact mode macro that creates a order selector from itself and a orderByDescending() call.
     *
     * Usage: penq::from(numberVec).penqOrderByDescendingItself().submit();
     *
     * \def penqThenBy(field)
     * Compact mode macro that creates a order selector and a thenBy() call.
     *
     * Usage: penq::from(vec).penqThenBy(it.field).submit();
     *
     * \def penqThenByDescending(field)
     * Compact mode macro that creates a order selector and a thenByDescending() call.
     *
     * Usage: penq::from(vec).penqThenByDescending(it.field).submit();
     *
     * \def penqThenByItself()
     * Compact mode macro that creates a order selector from itself and a thenBy() call.
     *
     * Usage: penq::from(numberVec).penqThenByItself().submit();
     *
     * \def penqThenByDescendingItself()
     * Compact mode macro that creates a order selector from itself and a thenByDescending() call.
     *
     * Usage: penq::from(numberVec).penqThenByDescendingItself().submit();
     *
     * \def penqSelect(field)
     * Compact mode macro that creates a selector and a select() call.
     *
     * Usage: penq::from(vec).penqSelect(field).submit();
     *
     * \def penqSelectMultiple(var, ...)
     * Compact mode macro that creates a tuple from a select() call.
     *
     * Usage: penq::from(vec).penqSelectMultiple(it, it.field1, it.field2).submit();
     *
     * \def penqAny(var, eval)
     * Compact mode macro that creates a predicated lambda and a any() call.
     *
     * Usage: penq::from(vec).penqAny(x, x.value <= 42);
     *
     * \def penqAnyValue(value)
     * Compact mode macro that creates a predicated that returns true if value is found in a any() call.
     *
     * Usage: penq::from(numberVec).penqAnyValue(42);
     *
     * \def penqAll(var, eval)
     * Compact mode macro that creates a predicated lambda and a all() call.
     *
     * Usage: penq::from(vec).penqAll(x, x.value <= 42);
     *
     * \def penqAllValue(value)
     * Compact mode macro that creates a predicated that returns true if value is found in a all() call.
     *
     * Usage: penq::from(numberVec).penqAll(42);
     *
     * \def penqFind(var, eval)
     * Compact mode macro that creates a predicated lambda and a find() call.
     *
     * Usage: penq::from(vec).penqFind(x, x.value <= 42);
     *
     * \def penqFindValue(value)
     * Compact mode macro that creates a predicated that returns true if value is found in a find() call.
     *
     * Usage: penq::from(numberVec).penqFindValue(42);
    */

    #define penqWhere(var, eval) where(PENQ_WHERE(var, eval))
    #define penqForEach(var, function) forEach(PENQ_FOREACH(var, function))
    #define penqForEachI(var, indexVar, function) forEach(PENQ_FOREACH_I(var, indexVar, function))
    #define penqOrderBy(field) orderBy(PENQ_ORDER_BY(field))
    #define penqOrderByItself() orderBy(PENQ_ORDER_BY_ITSELF())
    #define penqOrderByDescending(field) orderByDescending(PENQ_ORDER_BY(field))
    #define penqOrderByDescendingItself() orderByDescending(PENQ_ORDER_BY_ITSELF())
    #define penqThenBy(field) thenBy(PENQ_ORDER_BY(field))
    #define penqThenByItself() thenBy(PENQ_ORDER_BY_ITSELF())
    #define penqThenByDescending(field) thenByDescending(PENQ_ORDER_BY(field))
    #define penqThenByDescendingItself() thenByDescending(PENQ_ORDER_BY_ITSELF())
    #define penqSelect(field) select(PENQ_SELECT(field))
    #define penqSelectMultiple(var, ...) select(PENQ_SELECT_MULTIPLE(var, __VA_ARGS__))
    #define penqAny(var, eval) any(PENQ_ANY(var, eval))
    #define penqAnyValue(value) any(PENQ_ANY_VALUE(value))
    #define penqAll(var, eval) all(PENQ_ALL(var, eval))
    #define penqAllValue(value) all(PENQ_ALL_VALUE(value))
    #define penqFind(var, eval) find(PENQ_FIND(var, eval))
    #define penqFindValue(value) find(PENQ_FIND_VALUE(value))
/*! \} */ // end of addgroup penqCompactMode
#endif
/*! \} */ // end of group penqCompactMode

/*!
 * \namespace penq
 * \brief The main PENQ namespace, which can be overridden by defining PENQ_NAMESPACE before including <PENQ.h>.
 * \{
 */
namespace PENQ_NAMESPACE {

    namespace lib {
        //##########################################################################
        // * Concepts and Constrainers
        //##########################################################################

        //! Concept for iterable types with std::begin/std::end.
        template<typename T>
        concept Iterable = requires (T t) {
            std::begin(t);
            std::end(t);
        };

        //! Concept for callable selectors that can be invoked with a value of type T.
        template<typename F, typename T>
        concept Selector = requires (F f, T t) {
            f(t);
        };

        //! Concept for callable actions that can be invoked with a value of type T and return void.
        template <typename F, typename T>
        concept Action = requires(F f, T t) {
            { f(t) } -> std::same_as<void>;
        };

        //! Concept for callable actions that can be invoked with a value of type T and a value of std::size_t index, returns void.
        template <typename F, typename T>
        concept ActionI = requires(F f, T t, std::size_t i) {
            { f(t, i) } -> std::same_as<void>;
        };

        //! Concept for hashable types: std::hash<T> must be invocable and return a size_t-compatible value.
        template <typename T>
        concept Hashable = requires(const T& v) {
            { std::hash<T>{}(v) } -> std::convertible_to<std::size_t>;
        };
    }

    using u64 = std::uint64_t;
    using u32 = std::uint32_t;
    using u16 = std::uint16_t;
    using u8  = std::uint8_t;
    using sz  = std::size_t;
    using rsz = sz;

    using i64 = std::int64_t;
    using i32 = std::int32_t;
    using i16 = std::int16_t;
    using i8  = std::int8_t;

    constexpr i32 MAJOR_VERSION = 0; //!< PENQ major version
    constexpr i32 MINOR_VERSION = 3; //!< PENQ minor version
    constexpr i32 PATCH_VERSION = 0; //!< PENQ patch version

    /*!
     * \brief Returns the PENQ version as a string in the format "MAJOR.MINOR.PATCH".
     */
    PENQ_ND PENQ_INL static std::string versionToString() {
        return std::to_string(MAJOR_VERSION) + "." + std::to_string(MINOR_VERSION) + "." + std::to_string(PATCH_VERSION);
    }

    //##########################################################################
    // * PenqDataSet
    //##########################################################################

    //! Queryable, chainable dataset supporting filtering, sorting, join/set operations, and terminal queries.
    /*!
     * \tparam ValueType The element type stored by the dataset. Elements are
     * stored internally in a std::vector<ValueType>
     *
     * \note About thread safety:
     * - PenqDataSet is not currently thread-safe. Concurrent mutation or simultaneous
     *   materialization from multiple threads requires external
     *   synchronization.
     *
     * \note About iterators and const-references:
     * - Const references to PenqDataSet do NOT materialize the dataset,
     *   so make sure to call a terminal operation (like submit()) before
     *   passing const references around.
     * - const Iterators also do not materialize the dataset, they work directly
     *   with the internal std::vector<T> make sure to call
     *   a terminal operation (like submit()) before using const iterators.
     *
     * \section overview Overview
     * PenqDataSet supports filtering, multi-key sorting, joining/set
     * selection, operations and a set of terminal operations which materialize
     * the results.
     * The builtin query builder provides methods that build
     * typically rvalue-qualified queries, allowing chaining on temporaries.
     * Terminal operations (forEach, submit, select, find, etc.) will call
     * `materialize()` which applies accumulated filters, performs sorting,
     * and executes any join/set operations. Those join/set operations also
     * materializes the other PenqDataSet involved in the operation.
     *
     * \section rules Rules & state
     * - Filters must be added before sorting or any materialization.
     * - Sorting must be added after filtering and before any materialization.
     * - There must be only one primary sort (orderBy/orderByDescending), but as many subsequent sorts (thenBy/thenByDescending) as needed.
     * - Therefore, calling thenBy() before orderBy() and vice-versa will throw logic_error.
     * - Joining and set operations are materialization methods, but still are rvalue-qualified to allow chaining on temporaries.
     * - Materialization is triggered by terminal/utility operations they must ALWAYS be called last.
     *
     * \section complexity Complexity notation
     * - Filtering: O(n) where n is the current dataset size (one predicate
     *   evaluation per element per filter). Temporary results reserve space
     *   up-front to avoid reallocations.
     * - Sorting: O(n log n) with selector-based comparisons. Implementation
     *   minimizes selector invocations and supports multi-key sorting.
     * - Set operations: average O(n+m)
     *   with implementation using hashed containers reserved to reduce
     *   rehashing; some code paths may require comparable/ordered types
     *   depending on overloads used.
     *
     * \section examples Examples
     * Basic filtering and sorting:
     *
     * \code{.cpp}
     * auto result = penq::from(vec)
     *     .where(PENQ_WHERE(x, x.value > 0))
     *     .orderBy(PENQ_ORDER_BY(it.field))
     *     .thenByDescending(PENQ_ORDER_BY_ITSELF())
     *     .submit();
     * \endcode
     */
    template<typename ValueType> class PenqDataSet {
        using ContainerType = std::vector<ValueType>;
        using JoinSetOperationFn = std::pair<void(*)(PenqDataSet&, PenqDataSet&), PenqDataSet&>;

        using Iterator = typename ContainerType::iterator;
        using ConstIterator = typename ContainerType::const_iterator;
        using ReverseIterator = typename ContainerType::reverse_iterator;
        using ConstReverseIterator = typename ContainerType::const_reverse_iterator;

        enum class QueryState {
            Raw,
            Filtered,
            Sorted,
            ThenSorted,
            Materialized
        };

    public:
    /*! \name Constructors
     *  \{
     */
        //##########################################################################
        // * Constructors and Factory
        //##########################################################################

        //! Construct an empty dataset.
        PenqDataSet()
            : m_data(ContainerType())
        {}

        //! Construct from any iterable container.
        /*!
         * \tparam Container Any container that follows the C++ STL guidelines, it has to return a iterator from begin() and end()
         * \param container Source container whose elements will be copied into the dataset.
         */
        template<lib::Iterable Container>
        PenqDataSet(const Container& container)
            : m_data(ContainerType(container.begin(), container.end()))
        {}

        //! Construct from a move vector.
        /*!
         * \param vector Source container whose elements will be moved into the dataset.
         */
        PenqDataSet(std::vector<ValueType>&& vector)
            : m_data(std::move(vector))
        {}

        //! Construct from a raw array pointer.
        /*!
         * \param array Pointer to the array.
         * \param arraySize Number of elements in the array.
         */
        PenqDataSet(const ValueType* array, std::size_t arraySize)
            : m_data(ContainerType(array, array + arraySize))
        {}

        PenqDataSet(PenqDataSet&&) = default;
        PenqDataSet& operator=(PenqDataSet&&) = default;

    /*! \} */ // end of Constructors

    /*! \name Factory methods
     *  \{
     */
        //! Creates an empty dataset.
        static PenqDataSet Empty() {
            return PenqDataSet();
        }

        //! Generates a dataset with one repeated value.
        /*!
         * \param value Value to repeat.
         * \param amount Number of times to repeat the value.
         */
        static PenqDataSet Repeated(const ValueType& value, std::size_t amount) {
            if(amount == 0)
                return PenqDataSet();

            return PenqDataSet(ContainerType(amount, value));
        }
    /*! \} */ // end of Factory methods

    /*! \name Iterators
     * It's noteworthy the fact that const iterators do NOT materialize the dataset,
     * so make sure to call a terminal operation (like submit()) before using const iterators.
     * or passing const references of PenqDataSet around.
     *  \{
     */
        //##########################################################################
        // * Iterators
        //##########################################################################

        Iterator begin() { materialize(); return m_data.begin(); }
        Iterator end() { materialize(); return m_data.end(); }

        ConstIterator begin() const { return m_data.begin(); }
        ConstIterator cbegin() const {return m_data.begin(); }
        ConstIterator end() const { return m_data.end(); }
        ConstIterator cend() const { return m_data.end(); }

        ReverseIterator rbegin() { materialize(); return m_data.rbegin(); }
        ReverseIterator rend() { materialize(); return m_data.rend(); }

        ConstReverseIterator rbegin() const { return m_data.rbegin(); }
        ConstReverseIterator crbegin() const { return m_data.rbegin(); }
        ConstReverseIterator rend() const { return m_data.rend(); }
        ConstReverseIterator crend() const { return m_data.rend(); }
    /*! \} */ // end of iterators

    /*! \name Filter operations
     * \{
     */
        //##########################################################################
        // * Filter operations
        //##########################################################################

        //! Add a filter predicate to the query (call before sorting/materialization).
        /*!
         * \tparam Predicate Callable that takes a const ValueType& and returns bool.
         * \param pred Predicate to test elements.
         * \throws std::logic_error if called after sorting or materialization.
         * \note Rvalue-qualified; chain on temporaries or moved datasets.
         */
        template <typename Predicate>
            requires std::predicate<Predicate&, const ValueType&>
        PENQ_ND PENQ_INL PenqDataSet where(Predicate pred) && {
            // addFilter is rvalue-qualified; invoke it on an rvalue of *this
            return std::move(*this).addFilter([pred](const ValueType& item){ return pred(item); });
        }
    /*! \} */

    /*! \name Sorting Operations
     * \{
     */
        //##########################################################################
        // * Sorting Operations
        //##########################################################################

        //! Primary ascending sort using a selector. Only one primary-sort can be added in a query.
        /*!
         * \tparam Selector Callable that maps ValueType to a sortable key.
         * \param selector Key selector.
         * \throws std::logic_error if called after another orderBy(), thenBy() or materialization.
         * \note Rvalue-qualified; supports chaining.
         */
        template<lib::Selector<ValueType> Selector>
        PENQ_ND PenqDataSet orderBy(Selector selector) && {
            constexpr bool isAscending = true;
            constexpr bool isPrimary = true;

            sortFactory(std::move(selector), isAscending, isPrimary);

            return std::move(*this);
        }

        //! Primary descending sort using a selector. Only one primary-sort can be added in a query.
        /*!
         * \tparam Selector Callable that maps ValueType to a sortable key.
         * \param selector Key selector.
         * \throws std::logic_error if called after another orderBy(), thenBy() or materialization.
         * \note Rvalue-qualified; supports chaining.
         */
        template<lib::Selector<ValueType> Selector>
        PENQ_ND PenqDataSet orderByDescending(Selector selector) && {
            constexpr bool isAscending = false;
            constexpr bool isPrimary = true;

            sortFactory(std::move(selector), isAscending, isPrimary);

            return std::move(*this);
        }

        //! Secondary (thenBy) ascending sort using a selector. Can be called as many times as needed.
        /*!
         * \tparam Selector Callable that maps ValueType to a sortable key.
         * \param selector Key selector.
         * \throws std::logic_error if no primary sort was added before or called after materialization().
         * \note Rvalue-qualified, supports chaining.
         */
        template<lib::Selector<ValueType> Selector>
        PENQ_ND PenqDataSet thenBy(Selector selector) && {
            constexpr bool isAscending = true;
            constexpr bool isPrimary = false;

            sortFactory(std::move(selector), isAscending, isPrimary);

            return std::move(*this);
        }

        //! Secondary (thenBy) descending sort using a selector. Can be called as many times as needed.
        /*!
         * \tparam Selector Callable that maps ValueType to a sortable key.
         * \param selector Key selector.
         * \throws std::logic_error if no primary sort was added before or called after materialization().
         * \note Rvalue-qualified, supports chaining.
         */
        template<lib::Selector<ValueType> Selector>
        PENQ_ND PenqDataSet thenByDescending(Selector selector) && {
            constexpr bool isAscending = false;
            constexpr bool isPrimary = false;

            sortFactory(std::move(selector), isAscending, isPrimary);

            return std::move(*this);
        }
    /*! \} */

    /*! \name Joining and set operations
     * \{
     */
        //##########################################################################
        // * Joining and set operations
        //##########################################################################

        //! Join (union) with another dataset. Returns with unique-only elements.
        /*!
         * \details Similar to a SQL UNION / C# Linq union operation. It creates a PenqDataSet of unique
         * elements from both datasets. Renamed to join() due to union being a reserved keyword in C++.
         *
         * For hashable types, it uses a std::unordered_set internally for optimal performance.
         * Non-hashable types uses a std::set internally, which requires ValueType to be comparable/ordered.
         * \see append() to concatenate datasets without removing duplicates.
         * \param other Other dataset to join/union with.
         * \note Rvalue-qualified, supports chaining.
         */

        PENQ_ND PENQ_INL PenqDataSet join(PenqDataSet& other) && {
            if constexpr (std::equality_comparable<ValueType> && lib::Hashable<ValueType>) {
                JoinSetOperationFn fn { joinFnHashable, other };
                return std::move(*this).addJoinSetOp(fn);
            } else if constexpr (std::totally_ordered<ValueType>) {
                JoinSetOperationFn fn { joinFn, other };
                return std::move(*this).addJoinSetOp(fn);
            } else {
                static_assert((lib::Hashable<ValueType> && std::equality_comparable<ValueType>) || std::totally_ordered<ValueType>, "ValueType must be hashable+equality comparable or totally ordered");
            }
        }

        //! Alias for join(). Added to match C# LINQ terminology.
        /*!
         * \see join()
         */
        PENQ_ND PENQ_INL PenqDataSet operator|(PenqDataSet& other) && {
            return std::move(*this).join(other);
        }

        //! Appends itself with another dataset.
        /*!
         * \details Differently from join(), append() concatenates both datasets
         * The result operation is a dataset with all the elements of itself, at the end
         * the elements of the other one.
         * \note When materializing, the other dataset used will also be materialized.
         * \param other Other dataset to append with.
         * \note Rvalue-qualified, supports chaining.
         */
        PENQ_ND PENQ_INL PenqDataSet append(PenqDataSet& other) && {
            JoinSetOperationFn fn { appendFn, other };
            return std::move(*this).addJoinSetOp(fn);
        }

        //! Alias for append(). Added to match C# LINQ terminology.
        /*!
         * \see append()
         */
        PENQ_ND PENQ_INL PenqDataSet concat(PenqDataSet& other) && {
            return std::move(*this).append(other);
        }

        //! Alias for append()
        /*!
         * \see append()
         */
        PENQ_ND PENQ_INL PenqDataSet operator+(PenqDataSet& other) && {
            return std::move(*this).append(other);
        }

        //! Returns only the elements that are present in both datasets.
        /*!
         * \param other Other dataset to intersect with.
         * \note When materializing, the other dataset used will also be materialized.
         * \note Rvalue-qualified, supports chaining.
         */
        PENQ_ND PENQ_INL PenqDataSet intersect(PenqDataSet& other) && requires std::totally_ordered<ValueType> {
            JoinSetOperationFn fn { intersectFn, other };
            return std::move(*this).addJoinSetOp(fn);
        }

        PENQ_ND PENQ_INL PenqDataSet operator&(PenqDataSet& other) && requires std::totally_ordered<ValueType> {
            return std::move(*this).intersect(other);
        }

        //! Except with another dataset. Return elements that are not in the other dataset.
        /*!
         * \param other Other dataset whose elements will be compared.
         * \note When materializing, the other dataset used will also be materialized.
         * \note Rvalue-qualified, supports chaining.
         */
        PENQ_ND PENQ_INL PenqDataSet except(PenqDataSet& other) && requires std::totally_ordered<ValueType> {
            JoinSetOperationFn fn { exceptFn, other };
            return std::move(*this).addJoinSetOp(fn);
        }

        //! Remove duplicates from the dataset.
        /*!
         * \details Preserves the original order of elements. I.e. Each value's
         * first appearance is kept, subsequent duplicates are removed.
         * \note When materializing, the other dataset used will also be materialized.
         * \note Rvalue-qualified, supports chaining.
         */
        PENQ_ND PENQ_INL PenqDataSet distinct() && {
            if constexpr (std::equality_comparable<ValueType> && lib::Hashable<ValueType>) {
                JoinSetOperationFn fn { distinctFnHashable, *this };
                return std::move(*this).addJoinSetOp(fn);
            } else if constexpr (std::totally_ordered<ValueType>) {
                JoinSetOperationFn fn { distinctFnOrdered, *this };
                return std::move(*this).addJoinSetOp(fn);
            } else {
                static_assert((lib::Hashable<ValueType> && std::equality_comparable<ValueType>) || std::totally_ordered<ValueType>, "ValueType must be hashable+equality comparable or totally ordered");
            }
        }
    /*! \} */

    /*! \name Terminal operations
     * \{
     */
        //##########################################################################
        // * Terminal operations
        //##########################################################################

        //! Apply filters/sorts and return the resulting vector of elements.
        PENQ_ND std::vector<ValueType> submit() {
            materialize();
            return m_data;
        }

        //! Alias for submit(). Added to match C# LINQ terminology.
        /*!
         * \see submit()
         */
        PENQ_ND PENQ_INL std::vector<ValueType> copy() {
            return submit();
        }

        //! Check if any element matches the predicate.
        /*!
         * \tparam Predicate A predicate satisfying std::predicate with ValueType.
         * \param pred Predicate to test elements.
         * \return true if any element satisfies the predicate.
         */
        template <typename Predicate>
            requires std::predicate<Predicate&, const ValueType&>
        PENQ_ND bool any(Predicate pred){
            materialize();
            return std::any_of(m_data.begin(), m_data.end(), pred);
        }

        //! Check if all elements match the predicate.
        /*!
         * \tparam Predicate A predicate satisfying std::predicate with ValueType.
         * \param pred Predicate to test elements.
         * \return true if all elements satisfy the predicate.
         */
        template <typename Predicate>
            requires std::predicate<Predicate&, const ValueType&>
        PENQ_ND bool all(Predicate pred) {
            materialize();
            return std::all_of(m_data.begin(), m_data.end(), pred);
        }

        //! Check if the dataset is empty.
        PENQ_ND bool isEmpty() {
            materialize();
            return m_data.empty();
        }

        //! Check if the data set is empty without materializing.
        /*!
         * \details Const version that does not materialize, returns the empty based on the current state of the internal vector.
         * Be aware this doesn't mean the returned boolean will be related to the vector size at the construction of the DataSet,
         * if they materialize before calling this, the vector size will be after the materialized state.
         *
         * \note This may not reflect the actual emptiness after applying the queries.
        */
        PENQ_ND bool isEmpty() const noexcept {
            return m_data.empty();
        }

        //! Get the number of elements in the dataset.
        /*!
         * \details This method materializes the dataset. It's needed to apply filters/sorts/join/set operations.
         * This is why it's not const-qualified. If you need the current size without materializing, use the const version.
         * \return The number of elements in the dataset after materialization.
         */
        PENQ_ND std::size_t count() {
            materialize();
            return m_data.size();
        }

        //! Get the number of elements in the dataset without materializing.
        /*!
         * \details Const version that does not materialize, returns the current size of the internal vector.
         * Be aware this doesn't mean the returned count will be the size of vector at the construction of the DataSet,
         * if they materialize before calling this, the size will be after the materialized state.
         *
         * \note This may not reflect the actual number of elements after applying the queries.
         * \return The number of elements in the internal std::vector<T>.
        */
        PENQ_ND std::size_t count() const noexcept {
            return m_data.size();
        }

        //! Get the total sum of elements in the dataset, if ValueType is numeric.
        /*!
         * \return The total sum of elements.
         */
        PENQ_ND auto sum() {
            materialize();
            if constexpr (std::is_arithmetic_v<ValueType>) {
                return std::accumulate(m_data.begin(), m_data.end(), ValueType{});
            } else {
                static_assert(std::is_arithmetic_v<ValueType>, "ValueType must be numeric");
            }
        }

        //! Project elements into a new type via a selector and return a new dataset.
        /*!
         * \tparam Selector Callable mapping ValueType to ReturnType.
         * \param selector Mapping function.
         */
        template<lib::Selector<ValueType> Selector>
        PENQ_ND auto select(Selector selector) && {
            using ReturnType = std::decay_t<decltype(selector(std::declval<ValueType>()))>;

            materialize();
            std::vector<ReturnType> result;
            result.reserve(m_data.size());

            for (const auto& item : m_data) {
                result.push_back(selector(item));
            }

            return PenqDataSet<ReturnType>(std::move(result));
        }

        //! Apply an action to each element in the (materialized) dataset.
        /*!
         * \tparam Action Callable taking ValueType and returning void.
         * \param action Function to apply to each element.
         */
        template<lib::Action<ValueType> Action>
        void forEach(Action action) {
            materialize();

            for(auto& item : m_data) {
                action(item);
            }
        }

        //! Apply an action with index to each element in the (materialized) dataset.
        /*!
         * \tparam Action Callable taking (ValueType, std::size_t) and returning void.
         * \param action Function to apply to each element with its index.
         */
        template<lib::ActionI<ValueType> Action>
        void forEach(Action action) {
            materialize();

            sz index = 0;
            for(auto& item : m_data) {
                action(item, index);
                ++index;
            }
        }

        //! Find the first element matching the predicate.
        /*!
         * \tparam Predicate A predicate satisfying std::predicate with ValueType.
         * \param pred Predicate to test elements.
         * \return std::optional containing the element if found, otherwise std::nullopt.
         */
        template<typename Predicate>
            requires std::predicate<Predicate&, const ValueType&>
        PENQ_ND std::optional<ValueType> find(Predicate pred){
            materialize();
            auto it = std::find_if(m_data.begin(), m_data.end(), pred);
            return (it != m_data.end()) ? std::optional<ValueType>(*it) : std::nullopt;
        }

        //! Find the first element equal to the given value.
        /*!
         * \param value Value to search for.
         * \return std::optional containing the element if found, otherwise std::nullopt.
         */
        PENQ_ND std::optional<ValueType> find(const ValueType& value){
            materialize();
            auto it = std::ranges::find(m_data, value);
            return (it != m_data.end()) ? std::optional<ValueType>(*it) : std::nullopt;
        }

        //! Get the first element, if any.
        PENQ_ND std::optional<ValueType> first() {
            materialize();
            return !m_data.empty() ? std::optional<ValueType>(m_data.front()) : std::nullopt;
        }

        //! Get the first element or a default value if empty.
        /*!
         * \param defVal Default value returned if dataset is empty.
         */
        PENQ_ND ValueType firstOrDefault(const ValueType& defVal = ValueType{}) requires std::default_initializable<ValueType> {
            materialize();
            return !m_data.empty() ? m_data.front() : defVal;
        }

        //! Get the last element, if any.
        PENQ_ND std::optional<ValueType> last() {
            materialize();
            return !m_data.empty() ? std::optional<ValueType>(m_data.back()) : std::nullopt;
        }

        //! Get the last element or a default value if empty.
        /*!
         * \param defVal Default value returned if dataset is empty.
         */
        PENQ_ND ValueType lastOrDefault(const ValueType& defVal = ValueType{}) requires std::default_initializable<ValueType> {
            materialize();
            return !m_data.empty() ? m_data.back() : defVal;
        }

        //! Get the element at the given index, if within bounds.
        /*!
         * \param index Zero-based index.
         */
        PENQ_ND std::optional<ValueType> elementAt(std::size_t index) {
            materialize();
            return (index < m_data.size()) ? std::optional<ValueType>(m_data[index]) : std::nullopt;
        }

        //! Get the element at the given index or a default value if out of bounds.
        /*!
         * \param index Zero-based index.
         * \param defVal Default value returned if index is out of range.
         */
        PENQ_ND ValueType elementAtOrDefault(std::size_t index, const ValueType& defVal = ValueType{}) requires std::default_initializable<ValueType> {
            materialize();
            return (index < m_data.size()) ? m_data[index] : defVal;
        }

        //! Get a subrange of elements as a vector.
        /*!
         * \details Return a new dataset containing up to 'count' elements.
         * however, if count is defined -1 or UINT64_MAX, the return dataset
         * will contain all elements from startindex up until the end of the dataset. There's no throwing error.
         *
         * TL;DR It'll virtually skip elements until startIndex.
         * \param startIndex Starting index. (starts at 0)
         * \param count Subsequent number of elements to retrieve. (min = 1)
         */
        PENQ_ND std::vector<ValueType> getRange(std::size_t startIndex, std::size_t count) {
            materialize();
            if(startIndex >= m_data.size() || count == 0)
                return {};

            const bool takeAll = (count > (m_data.size() - startIndex)) || (count == SIZE_MAX);
            sz endIndex = takeAll ? m_data.size() : startIndex + count;

            if(endIndex < startIndex)
                throw std::logic_error("Integer overflow in PenqDataSet<T>::getRange().");

            endIndex = std::min(endIndex, m_data.size());

            ContainerType result(m_data.begin() + startIndex, m_data.begin() + endIndex);
            return std::move(result);
        }

        //! Skip a number of elements and return the rest.
        /*!
         * \details Equivalent to getRange(count, SIZE_MAX).
         * \param count Number of elements to skip.
         */
        PENQ_ND PENQ_INL std::vector<ValueType> skip(std::size_t count) {
            return getRange(count, SIZE_MAX);
        }

        //! Skip elements while the predicate is true, then return the rest.
        /*!
         * \tparam Predicate A predicate satisfying std::predicate with ValueType.
         * \param pred Predicate to test elements.
         */
        template <typename Predicate>
            requires std::predicate<Predicate&, const ValueType&>
        PENQ_ND std::vector<ValueType> skipWhile(Predicate pred) {
            materialize();

            sz i = 0;

            while (i < m_data.size() && pred(m_data[i]))
                ++i;

            return getRange(i, SIZE_MAX);
        }

        //! Compare datasets for equality (same size, element-wise equality and same sorting).
        /*!
         * \param other Dataset to compare with.
         * \note The other dataset will be materialized.
         * \return true if both datasets have same elements in the same order.
         */
        PENQ_ND bool isEquals(PenqDataSet& other) requires std::equality_comparable<ValueType> {
            materialize();
            other.materialize();

            if(m_data.size() != other.m_data.size())
                return false;

            return std::equal(m_data.begin(), m_data.end(), other.m_data.begin());
        }

        //! alias to isEquals()
        /*!
         * \see isEquals()
         */
        PENQ_ND PENQ_INL bool operator==(PenqDataSet& other) requires std::equality_comparable<ValueType> {
            return isEquals(other);
        }

        //! Compare datasets for equality (same size and element-wise equality).
        /*!
         * \details This ignores the order of elements. It's slower than isEquals()
         * as it requires copying both datasets before comparison.
         * If ignoreDuplicate is true, it will ignore order and copy both to a std::set,
         * thus skipping the internal sorting with the copied datasets.
         * \param other Dataset to compare with.
         * \param ignoreDuplicate If true, ignores duplicate elements.
         * \note The other dataset will be materialized.
         * \return true if both datasets have same elements in the same order.
         */
        PENQ_ND bool isEqualsIgnoreOrder(PenqDataSet& other, bool ignoreDuplicate = false) requires std::totally_ordered<ValueType> {
            materialize();
            other.materialize();

            if(ignoreDuplicate) {
                std::set<ValueType> set1(m_data.begin(), m_data.end());
                std::set<ValueType> set2(other.m_data.begin(), other.m_data.end());

                return set1 == set2;
            }

            if(m_data.size() != other.m_data.size())
                return false;

            auto sortedThis = m_data;
            auto sortedOther = other.m_data;

            std::sort(sortedThis.begin(), sortedThis.end());
            std::sort(sortedOther.begin(), sortedOther.end());

            return std::equal(sortedThis.begin(), sortedThis.end(), sortedOther.begin());
        }
    /*! \} */

    private:

        //##########################################################################
        // * Static functions
        //##########################################################################

        PENQ_JOIN_SET_FN_DEF(joinFn) {
            sz aSize = a.m_data.size();
            sz bSize = b.m_data.size();

            std::set<ValueType> seen(a.m_data.begin(), a.m_data.end());
            seen.insert(b.m_data.begin(), b.m_data.end());
            a.m_data = intercalateSeen(seen, a, b, aSize, bSize);
        }

        PENQ_JOIN_SET_FN_DEF(joinFnHashable) {
            sz aSize = a.m_data.size();
            sz bSize = b.m_data.size();

            std::unordered_set<ValueType> seen(aSize + bSize);
            a.m_data = intercalateSeen(seen, a, b, aSize, bSize);
        }

        PENQ_JOIN_SET_FN_DEF(appendFn) {
            a.m_data.insert(a.m_data.end(), b.m_data.begin(), b.m_data.end());
        }

        PENQ_JOIN_SET_FN_DEF(intersectFn) {
            sz aSize = a.m_data.size();
            sz bSize = b.m_data.size();

            std::set<ValueType> setA(a.m_data.begin(), a.m_data.end());
            std::set<ValueType> setB(b.m_data.begin(), b.m_data.end());
            std::set<ValueType> intersected;

            std::set_intersection(
                setA.begin(), setA.end(),
                setB.begin(), setB.end(),
                std::inserter(intersected, intersected.begin())
            );

            if(intersected.size() == 0){
                a.m_data.clear();
                return;
            }

            a.m_data = intercalateSeen(intersected, a, b, aSize, bSize);
        }

        PENQ_JOIN_SET_FN_DEF(exceptFn) {
            sz aSize = a.m_data.size();
            sz bSize = b.m_data.size();

            std::set<ValueType> setA(a.m_data.begin(), a.m_data.end());
            std::set<ValueType> setB(b.m_data.begin(), b.m_data.end());
            std::set<ValueType> exceptions;

            std::set_difference(
                setA.begin(), setA.end(),
                setB.begin(), setB.end(),
                std::inserter(exceptions, exceptions.begin())
            );

            if(exceptions.size() == 0){
                a.m_data.clear();
                return;
            }

            a.m_data = intercalateSeen(exceptions, a, b, aSize, bSize);
        }

        PENQ_JOIN_SET_FN_DEF(distinctFnHashable) {
            sz aSize = a.m_data.size();

            if (aSize <= 1)
                return;

            std::unordered_set<ValueType> seen;
            seen.reserve(aSize);
            ContainerType result;
            result.reserve(aSize);

            for (const auto& item : a.m_data) {
                auto [it, inserted] = seen.insert(item);
                if (inserted) {
                    result.push_back(item);
                }
            }
            a.m_data = std::move(result);
        }

        PENQ_JOIN_SET_FN_DEF(distinctFnOrdered) {
            sz aSize = a.m_data.size();

            if (aSize <= 1)
                return;

            std::set<ValueType> added;
            ContainerType result;
            result.reserve(aSize);

            for (const auto& item : a.m_data) {
                if (added.insert(item).second) {
                    result.push_back(item);
                }
            }
            a.m_data = std::move(result);
        }

        //##########################################################################
        // * Helper methods
        //##########################################################################

        PENQ_ND static std::vector<ValueType> intercalateSeen(std::unordered_set<ValueType>& seen, const PenqDataSet& a, const PenqDataSet& b, std::size_t const aSize, std::size_t const bSize){
            std::vector<ValueType> result;
            result.reserve(aSize + bSize);

            sz i = 0;
            sz j = 0;
            for(; (i  < aSize || j < bSize); ){
                if(i < aSize){
                    if (seen.insert(a.m_data[i]).second)
                        result.push_back(a.m_data[i]);

                    ++i;
                }

                if(j < bSize){
                    if (seen.insert(b.m_data[j]).second)
                        result.push_back(b.m_data[j]);

                    ++j;
                }
            }

            return result;
        }

        PENQ_ND static std::vector<ValueType> intercalateSeen(const std::set<ValueType>& allowed, const PenqDataSet& a, const PenqDataSet& b, std::size_t const aSize, std::size_t const bSize){
            std::vector<ValueType> result;
            result.reserve(aSize + bSize);
            std::set<ValueType> added;

            for(std::size_t i = 0, j = 0; (i  < aSize) || (j < bSize); ){
                if(i < aSize){
                    const auto& va = a.m_data[i];
                    if (allowed.contains(va) && added.insert(va).second)
                        result.push_back(va);

                    ++i;
                }

                if(j < bSize){
                    const auto& vb = b.m_data[j];
                    if (allowed.contains(vb) && added.insert(vb).second)
                        result.push_back(vb);

                    ++j;
                }
            }

            return result;
        }

        PENQ_ND PenqDataSet addFilter(std::function<bool(const ValueType&)> filter) && {
            if(m_state != QueryState::Raw && m_state != QueryState::Filtered)
                throw std::logic_error("Cannot add filters after sorting or materialization.");

            m_filters.push_back(std::move(filter));
            m_state = QueryState::Filtered;
            return std::move(*this);
        }

        PENQ_ND PenqDataSet addJoinSetOp(JoinSetOperationFn fn) && {
            if(isMaterialized())
                throw std::logic_error("Cannot add join/set operations after materialization.");

            m_joinSetOps.push_back(fn);
            m_state = QueryState::ThenSorted;
            return std::move(*this);
        }

        template<lib::Selector<ValueType> Selector>
        void sortFactory(Selector&& selector, bool isAscending, bool isPrimary){
            if(isMaterialized())
                throw std::logic_error("Cannot sort after materialization.");

            if(isPrimary){
                if(m_state == QueryState::Sorted || m_state == QueryState::ThenSorted)
                    throw std::logic_error("Cannot call orderBy multiple times.");

                m_sorts.clear();
            } else {
                if(m_state != QueryState::Sorted && m_state != QueryState::ThenSorted)
                    throw std::logic_error("thenBy() can only be called after orderBy() or another thenBy()");
            }

            m_sorts.emplace_back(
                [selector](const ValueType& a, const ValueType& b) {
                    return selector(a) < selector(b);
                }, isAscending
            );

            m_state = isPrimary ? QueryState::Sorted : QueryState::ThenSorted;
        }

        constexpr bool isMaterialized() const noexcept {
            return m_state == QueryState::Materialized;
        }

        void materialize() {
            if(isMaterialized() || (m_filters.empty() && m_sorts.empty() && m_joinSetOps.empty()))
                return;

            if(!(m_filters.empty() && m_sorts.empty())){
                auto tempData = ContainerType();
                tempData.reserve(m_data.size());

                applyFilters(tempData);
                applySorts(tempData);

                m_data = std::move(tempData);
            }

            applyJoinSetOps();

            m_state = QueryState::Materialized;
        }

        PENQ_INL void applyFilters(ContainerType& tempData){
            for(const auto& item : m_data){
                bool isValid = true;
                for(const auto& filter : m_filters){
                    if(!filter(item)){
                        isValid = false;
                        break;
                    }
                }

                if(isValid)
                    tempData.push_back(item);
            }
        }

        PENQ_INL void applySorts(ContainerType& tempData){
            if(!m_sorts.empty()){
                std::sort(tempData.begin(), tempData.end(),
                    [this](const ValueType& a, const ValueType& b) {
                        for (const auto& [comparator, ascending] : m_sorts ){
                            bool lt = comparator(a, b);
                            bool gt = comparator(b, a);
                            if(lt && !gt)
                                return ascending;
                            else if(!lt && gt)
                                return !ascending;
                        }
                        return false;
                    }
                );
            }
        }

        PENQ_INL void applyJoinSetOps(){
            if(!m_joinSetOps.empty()){
                for(auto& joinOp : m_joinSetOps){
                    joinOp.second.materialize();
                    joinOp.first(*this, joinOp.second);
                }
                m_joinSetOps.clear();
            }
        }

        QueryState m_state{QueryState::Raw};
        ContainerType m_data;
        std::vector<std::function<bool(const ValueType&)>> m_filters;
        std::vector<std::pair<std::function<bool(const ValueType&, const ValueType&)>, bool>> m_sorts;
        std::vector<JoinSetOperationFn> m_joinSetOps;
    };

    template <lib::Iterable Container>
    //! Create a PenqDataSet from any iterable container.
    /*!
     * \tparam Container Any container that follows the C++ STL guidelines, it has to return a iterator from begin() and end()
     * \param container Source container whose elements are copied into the dataset.
     */
    PENQ_ND auto from(const Container& container) {
        using ValueT = std::remove_cvref_t<decltype(*std::begin(container))>;
        return PenqDataSet<ValueT>(container);
    }
    //! Create a PenqDataSet from moving a vector.
    /*!
     * \tparam Container Any container that follows the C++ STL guidelines, it has to return a iterator from begin() and end()
     * \param container Source container whose elements will be copied into the dataset.
     */
    template <typename T>
    PENQ_ND auto from(std::vector<T>&& vector) {
        return PenqDataSet<T>(std::move(vector));
    }

    template <typename T>
    //! Create a PenqDataSet from a raw array pointer and size.
    /*!
     * \param arrayPtr Pointer to the first element.
     * \param size Number of elements in the array.
     */
    PENQ_ND auto from(const T* arrayPtr, std::size_t size){
        return PenqDataSet<T>(arrayPtr, size);
    }

    template <typename T>
    //! Create a new PenqDataSet by copying an existing dataset (useful for non-materialized copies).
    /*!
     * \param dataSet Source dataset to copy.
     */
    PENQ_ND auto from(PenqDataSet<T>& dataSet) {
        auto temp = PenqDataSet<T>(dataSet).copy();
        return PenqDataSet<T>(std::move(temp));
    }
}

#undef PENQ_ND
#undef PENQ_INL
#undef PENQ_NOINL
#undef PENQ_JOIN_SET_FN_DEF

/*! \} */ // end of namespace PENQ_NAMESPACE

/*
 *******************************************************************************************************************
 * PENQ.h
 *******************************************************************************************************************
 *                                       This file is part of PENQ
 *                                    licensed under the MIT License.
 *                                   Copyright (©) 2025 Victor de Melo
 *******************************************************************************************************************
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
 * documentation files (the “Software”), to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software,
 * and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

 * The above copyright notice and this permission notice shall be included in all copies or substantial portions
 * of the Software.

 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED
 * TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
 * THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION
 * OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 *******************************************************************************************************************
*/
