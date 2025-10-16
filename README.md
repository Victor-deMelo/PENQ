# PENQ

A single-header, MIT-licensed, library with dataset querying inspired by C#'s LINQ.
Made for easier and cleaner queries. It utilises function chaining to provide efficient query-building.

## How does it work?
The template class `PenqDataSet<T>` is a query builder that
chains methods as querying, filtering, and sorting. It stores the data in internal
containers that do not affect the original source, but the original can be moved into it.
`PenqDataSet` supports filtering, multi-key sorting, joining and set-selection
operations.

Only terminal operations (submit, copy, forEach, select, find, etc.) calls
`materialize()`, which applies accumulated filters, sorts,
and executes any join/set operations. This enables optimal performance,
as it avoids unnecessary copies during query building.

##### Noteworthy
- Materialization is only triggered when necessary, if there are no filters or sorts left to do, nothing is done. Do not worry about calling multiple terminal operations from a single `PenqDataSet`, just make sure to materialize before passing the data around.
- Excluding terminal ops, methods are rvalue-qualified ("&&") to enable efficient chaining. You'll get the lower verbosity with higher performance, e.g. penq::from(vec).where(...).orderBy(...)
- Provides several set operations (distinct, join, intersect, except).
- Methods are constrained, leading to compatibility compile-time checks.

### Usage Examples:

##### Example 1: Simple filtering and sorting
**PENQ (compact mode):**
``` cpp
#define PENQ_COMPACT_MODE
#include "PENQ.h"

int main() {
    std::vector<int> numbers = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};

    penq::from(std::move(numbers))
        .penqWhere(n, n % 2 == 0)
        .penqOrderByDescendingItself()
        .penqForEach(n, i, {
            LOG_INFO("Number[" << i << "]: " << n << "."); // LOG_INFO is NOT INCLUDED in PENQ, it's just a pseudo-function.
        });
}

// output:
// [INFO]: Number[0]: 10.
// [INFO]: Number[1]: 8.
// [INFO]: Number[2]: 6.
// [INFO]: Number[3]: 4.
// [INFO]: Number[4]: 2.
```

##### Example 2: Querying structs
**PENQ:**
```cpp
#include <cstdint>
#include <string>
#include "PENQ.h"

int main() {
    struct Person {
        std::string firstName;
        std::string lastName;
        std::uint32_t age;
    };

    std::vector<Person> employees = {
        {"Alice",   "Smith",        30},
        {"Bob",     "Johnson",      25},
        {"Carol",   "Williams",     40},
        {"Dave",    "Brown",        28},
        {"Evelyn",  "Davis",        35},
        {"Jeremy",  "Davis",        35},
        {"Jeremy",  "Johnson",      18},
        {"Jeremy",  "Kennedy",      27},
    };

    auto orderedList =
        penq::from(employees)
            .where(PENQ_WHERE(p, p.age > 25))
            .orderBy(PENQ_ORDER_BY(age))
		    .submit();

    // This one is not materialized, useful for multiple different terminal operations.
    auto allJeremies =
        penq::from(employees)
            .where(PENQ_WHERE(p, p.firstName == "Jeremy"))
            .orderBy(PENQ_ORDER_BY(lastName));


    // Iteration with lambdas and function pointers.
    allJeremies.forEach(PENQ_FOREACH(
        p, { LOG_INFO(p.firstName); } // LOG_INFO is NOT INCLUDED in PENQ, it's just a pseudo-function.
    ));

    auto printAges = [] (int n) { LOG_INFO(n); }; // LOG_INFO NOT included.

    penq::from(allJeremies)
            .select(PENQ_SELECT(age))
            .forEach(printAges);

   // Filtering
    auto allJeremiesAgesAndLastNames =
        penq::from(allJeremies)
            .select(PENQ_SELECT_MULTIPLE(p, p.age, p.lastName))
			.submit();

    auto elderlyEmployeeCount =
        penq::from(employees)
            .where(PENQ_WHERE(p, p.age > 60))
            .count();
```

# FAQ

### Licensing

This library is MIT-licensed. You're able, free of charge, to modify and redistribute it, but attribution is appreciated. For more information, check the LICENSE in the repository for do's and don'ts.

### How to properly utilise this library?

The library is a header-only template library made for C++20. It's safe to include the file anywhere in your code.

Some helper macros are provided to reduce verbosity, like `PENQ_WHERE()`, `PENQ_FOREACH()`, etc. For example, `PENQ_WHERE(var, eval)`, which expands to the predicate: `[](const auto& var) -> bool { return eval; }`.

There's subset of macros  disabled by default, as they do not follow the standard naming conventions. They reduce verbose even more, with macros named like `penqWhere()`, `penqForEach()`, etc.
They encapsulate both the method call and the helper macro. For example: `penqWhere(var, eval)` expands to `where(PENQ_WHERE(var, eval))`. To enable those macros, define
`PENQ_COMPACT_MODE` before including the header.

If you define `PENQ_NAMESPACE`, you can override the default namespace. Avoid this unnecessary step, it's useful to if needed.

**NOTE:** These configurations only work within the first include in the project, subsequent includes are protected by #pragma once.

```cpp
#define PENQ_NAMESPACE optional_custom_namespace
#define PENQ_COMPACT_MODE // also optional.
#include "PENQ.h"
```

### Documentation
The library is filled with Doxygen annotations following the Qt style. E.g.:
```cpp
//! A class description example.
/*!
 \details A more elaborate class description.
*/
class ExampleClass {};
```

### Why not just use std::ranges or std::views?

###### Key Differences
The verbosity is kept at minimal while readability at high. There's not a significant
difference in lines, but methods provides a clean way to recognize the exact querying.
Also includes easy iteration and indexed iteration via `forEach()`/`penqForEach()` and `forEachI()`/`penqForEachI()`.

std::ranges may still provide faster querying that PENQ in it's current implementation.
Although there are no measures done at this point, the abstraction from PENQ do come at a cost.

The project's goal is to be a simple lightweight query-builder with low verbosity. The methods implemented
focus on maintaining readability as a priority with easy chaining. The differences from a compact mode PENQ
to std::ranges are quite substantial.

The following examples demonstrate the verbosity difference, comparing PENQ (with `PENQ_COMPACT_MODE` enabled) against equivalent `std::ranges` implementations.

###### Example 1:
**Task:** Filter even numbers and sort them in descending order.

*std::ranges:*
```cpp
#include <ranges>
#include <algorithm>
#include <vector>

std::vector<int> numbers = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};

auto filtered = numbers
    | std::views::filter([](int n) { return n % 2 == 0; });

std::vector<int> result(filtered.begin(), filtered.end());
std::ranges::sort(result, std::greater<>());
// result: {10, 8, 6, 4, 2}
```

*PENQ:*
```cpp
#define PENQ_COMPACT_MODE
#include "PENQ.h"

std::vector<int> numbers = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};

auto result = penq::from(numbers)
    .penqWhere(n, n % 2 == 0)
    .penqOrderByDescendingItself()
    .submit();
// result: {10, 8, 6, 4, 2}
```

###### Example 2:
**Task:** Sort employees by age (ascending), then by last name (descending).

*std::ranges:*
```cpp
struct Employee {
    std::string firstName;
    std::string lastName;
    int age;
};

std::vector<Employee> employees = { /* ... */ };
std::vector<Employee> result = employees;

std::ranges::sort(result, [](const auto& a, const auto& b) {
    if (a.age != b.age) return a.age < b.age;
    return a.lastName > b.lastName;
});
```

*PENQ:*
```cpp
struct Employee {
    std::string firstName;
    std::string lastName;
    int age;
};

std::vector<Employee> employees = { /* ... */ };

auto result = penq::from(employees)
    .penqOrderBy(age)
    .penqThenByDescending(lastName)
    .submit();
```

###### Example 3:
**Task:** Extract ages from employees older than 25.

*std::ranges:*
```cpp
auto filtered = employees
    | std::views::filter([](const auto& e) { return e.age > 25; })
    | std::views::transform([](const auto& e) { return e.age; });

std::vector<int> ages(filtered.begin(), filtered.end());
```

**PENQ:**
```cpp
auto ages = penq::from(employees)
    .penqWhere(e, e.age > 25)
    .penqSelect(age)
    .submit();
```

###### Example 4:
**Task:** Find the first employee named "Jeremy".

*std::ranges:*
```cpp
auto it = std::ranges::find_if(employees,
    [](const auto& e) { return e.firstName == "Jeremy"; });

std::optional<Employee> found = (it != employees.end())
    ? std::optional(*it)
    : std::nullopt;
```

*PENQ:*
```cpp
std::optional<Employee> found = penq::from(employees)
    .penqFind(e, e.firstName == "Jeremy");
```

###### Example 5:
**Task:** Count employees older than 30.

*std::ranges:*
```cpp
auto count = std::ranges::count_if(employees,
    [](const auto& e) { return e.age > 30; });
```

*PENQ:*
```cpp
auto count = penq::from(employees)
    .penqWhere(e, e.age > 30)
    .count();
```

###### Example 6:
**Task:** Find common elements between two datasets.

*std::ranges:*
```cpp
std::vector<int> vectorA = { /* ... */ };
std::vector<int> vectorB = { /* ... */ };

std::ranges::sort(vectorA);
std::ranges::sort(vectorB);

std::vector<int> intersection;
std::ranges::set_intersection(vectorA, vectorB,
    std::back_inserter(intersection));
```

*PENQ:*
```cpp
auto setA = penq::from(vectorA);
auto setB = penq::from(vectorB);

auto intersection = std::move(setA)
    .intersect(setB)
    .submit();
```

###### Example 7:
**Task:** Filter, sort, project, and iterate with index.

*std::ranges:*
```cpp
auto filtered = employees
    | std::views::filter([](const auto& e) { return e.age > 25; });

std::vector<Employee> sorted(filtered.begin(), filtered.end());
std::ranges::sort(sorted, [](const auto& a, const auto& b) {
    if (a.lastName != b.lastName) return a.lastName < b.lastName;
    return a.firstName < b.firstName;
});

std::size_t i = 0;
for (const auto& e : sorted) {
    std::cout << i << ": " << e.firstName << " " << e.lastName << "\n";
    ++i;
}
```

*PENQ:*
```cpp
penq::from(employees)
    .penqWhere(e, e.age > 25)
    .penqOrderBy(lastName)
    .penqThenBy(firstName)
    .penqForEachI(e, i, {
        std::cout << i << ": " << e.firstName << " " << e.lastName << "\n";
    });
```

### Are there other dependencies from other open-source libraries?
No. This repository is independent, all functions needed are included in the C++ STL.

### What does PENQ stand for?
Purple Engine Querying, where "Purple Engine" is a soon-to-be cross-platform game engine written in C++23.

