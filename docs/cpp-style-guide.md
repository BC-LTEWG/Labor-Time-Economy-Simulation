# Base
- **B1** We mostly follow the [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html). Where this guide differs from that one, this guide wins. Anything it does not cover is the reviewer's call. The rules are numbered following Google, so they may appear out of order in this document.

# Files
- **F1** Header files. File names end in `h`. If the file contains a class or structure type (`struct`) definition, it should contain only one principal class or structure type definition, but may contain closely-related structure type or class definitions. All such files should be placed in the top-level directory `header`.
- **F2** The name of the file is the name of the principal type defined therein, which should be in UpperCamelCase: `class Person` is defined in `Person.h` and `Person.cpp`. If a header file contains other global data, not a type definition, its name should be simple, but also in upper-case camel case: `Constants.h` for symbolic constant definitions. Exceptions are `main.cppp` (in directory `src`) and any file copied from a third-party library.
- **F3** Implementation (source code) files. Every type definition header file should have a corresponding source code file, with the same name (F2). All functions should be defined out of line, and the out-of-line definitions should be placed in the appropriate source code files. All source code files should be placed in the `src` top-level directory. `main.cpp` contains the `main` function and belongs in the `src` directory.
- **F4** Makefile. A project-level makefile should appear at the top level and should be named `makefile`. Subdirectories may contain makefiles temporarily for development purposes, but they must eventually be removed.

# Code within a File
- **C1** Avoid long lines. Limit lines to (about) 80 characters. Use `:set cc=80` to have Vi draw a vertical line at column 80. (Use `:set cc=` to make the vertical line disappear.) Exceptions may occur, e.g., in cases of long identifier names. The rule is to minimize the number of exceptions and to minimize the length of those exceptions.
- **C2** Avoid comments. Use self-explanatory names and clear logic instead. Comments are permissible if the logic is unavoidably complex or to warn the developer of hidden dependencies. Comments may refer to documentation elsewhere in the repository for fuller explanations. We avoid comments because they are hard to keep up to date as the code changes --- so remember to check comments when you change code to which the comments refer.
- **C3** Avoid long functions. If you feel the need for comments or vertical spaces within a function, your function is probably too long and complicated and should be refactored into smaller functions. Each function should "do only one thing and do it well."

# Order Within a File
The following sections must be separated from each other by single vertical spaces.
- **O1** `#pragma once` declaration (header only). Note that this choice is controversial, because `#pragma once` has not been accepted into the C++ language standard, and probably never will be. All widely-used modern C++ compilers support it, however. 
- **O2** `#include` directives in this order, each group alphabetical: the file's own header (`Person.cpp` includes `Person.h` first), C system headers, C++ standard library headers, other libraries' headers (`Eigen`), project headers. Include only the headers that the compiler needs for the symbols in the current file!
- **O3** Symbolic constants defined through the `#define` directive. These should be avoided, except (perhaps) for those used for conditional compilation. Symbolic constants, in general, should be global "variables" qualified as `const` and defined in `header/constants.h`. Include only the necessary headers!
- **O4** Type definitions. Accessory type definitions (such as structure type definitions of types used in class definitions) should come first.
  - Within a class definition, the `public` section comes before the `private` section. The `public` section should contain public (API) functions only, with constructors and destructor coming first:
    - Default constructor (if any)
    - Non-default constructors (if any)
    - Copy constructor (if any)
    - Destructor (if any)
    - Other API functions (if any).
  - Enumeration types, wherever possible, should be associated with specific classes and should be defined within their respective class definitions. Typically, an enumeration type belongs in the `public` section.
  - The `private` section should list functions above fields.
  - Structure types should not use access specifiers at all — they should only be used for cases where everything is `public` (by default), and should be used for types that serve primarily as mere data containers.
- **O5** Function definitions. Overloaded functions should occur in sequence, with overloads using smaller (or empty) parameter lists coming first.

# Symbol Names
- **N7** Custom-defined types (class, structure, union, and enumeration types) are named in UpperCamelCase: `Person`, `PublicSector`.
- **N8** Functions (other than constructors and destructors) are in lower\_snake\_case: `compute_fic()`.
- **N9** Global and local variables (including function parameters), and local constants (but not global constants) are in lower\_snake\_case.
- **N10** Data members are in lower\_snake\_case, with no prefix or suffix: `balance_hours`.
- **N11** Global constants (defined in `constants.h`) are in ALL\_CAPS\_SNAKE\_CASE: `WORK_WEEK_MAX_HOURS`.
- **N12** Enumerators in enumeration types are `k` + UpperCamelCase: `kHealthy`.

# Horizontal Spacing
- **H1** Four spaces for every indentation level. Do _not_ use tab characters!
- **H2** One space before and after the `*` used as part of a type designation in a declaration: `Person * person`. The `&` goes with the type name: `Person& person`.
- **H3** One space before and after a binary arithmetic, relational, or logical operator and before and after the assignment operator: `-`, `+`, `*`, `/`, `%`, `==`, `!=`, `<`, `<=`, `>=`, `>`, `&&`, `||`, `<<`, `>>`, `&`, `|`
- **H4** No space around a member access operator: `person.get_age()`, `person->get_age()`
- **H5** No space between a unary operator and its operand: `*deref`, `!value`, `++value`, `value++`, `--value`, `value--`, `~bit_flip`.

# Vertical Spaces
- **V1** _No_ vertical spaces within a function body. If you are tempted to insert a vertical space in a function body, you should probably break the function up into smaller functions.

# Language Features
- **L1** No `auto`, unless the type is very long and complicated. Write the type.
- **L2** When a value that the upstream logic must prevent shows up anyway (0 units in a plan, a plan with no workers), throw an exception with a meaningful message. Do not guard against it silently.
- **L3** Braces always, even around a block consisting of a single statement.

# Rule Ids
Every rule has an id, so that a review can cite one: "N21: `h` → `hours_worked`". Letters: B base, F files, C code within a file, O order within a file, N names, H horizontal spacing, V vertical spaces, L language features, D design, W docs, G git (in `git-workflow.md`). When no rule fits, ask. If a name is hard to find, the design is usually wrong (N131).

# Names: Principles
| Id | Rule |
|---|---|
| N1 | A name says **what** it is, in **which unit**, and in **which role**. A reader who sees only the name can guess all three. |
| N2 | Domain words come from the book (GIC) and the glossary below, not from programming jargon. |
| N3 | One concept, one word, everywhere: code, docs, CSV columns, logs, plots. |
| N4 | One word, one concept. If a word has two meanings, one of them gets another word. A unit is not a concept: `hours` is the unit of labor time (`labor_hours`) and of simulated time (`sim_time`). |
| N5 | Same shape of name for the same kind of thing. Once `work_week_max_hours` exists, it is not `max_hours_per_week` elsewhere. |
| N6 | Long and clear beats short and cryptic. The length of a name grows with its scope: a 3-line loop may use `i`; a class member may not. |

# Names: Form
In addition to Symbol Names above.

| Id | Kind | Form | Example |
|---|---|---|---|
| N15 | Macros (avoid them, see above) | `LTE_ALL_CAPS` | `LTE_ASSERT` |
| N16 | Namespaces | short `lowercase` | `lte` |
| N17 | Template parameters | UpperCamelCase noun | `Value`, `Key` |
| N19 | Acronyms are words | `FicRule`, `fic`, `CsvWriter` | not `FICRule`, `CSVWriter` |
| N20 | Spelling | US English, as in the project name: `labor`, not `labour`. Quotes from the book keep their spelling. | |

# Names: Words
| Id | Rule | Bad | Good |
|---|---|---|---|
| N21 | Full words. No abbreviations except the list in N22. | `h`, `qty`, `cnt`, `prc`, `pp`, `cg` | `hours_worked`, `quantity_units`, `worker_count`, `consumer_good` |
| N22 | Allowed abbreviations: `id`, `min`, `max`, `csv`, `json`, `io`, `sim` (simulated), and book terms in the glossary (`fic`). Nothing else without adding it here. The random generator is `rand_gen`. | | |
| N23 | No vague words: `data`, `info`, `value` (alone), `item`, `object`, `thing`, `stuff`, `temp`, `tmp`, `result` (except the one returned value of a short function), `flag`, `status` (alone), `type` (alone), `misc`. | `plan_data`, `tmp` | `plan_summary`, `unmet_demand_units` |
| N24 | No noise words: `the_`, `my_`, `a_`, `_obj`, `_var`, `_list` (say what is in it), `_struct`. | `the_firm`, `order_list` | `supplier`, `pending_orders` |
| N25 | No type in the name: `dbl_rate`, `p_person`, `vec_orders`, `str_name`. The type is in the declaration. | `vec_workers` | `workers` |
| N26 | Spell out the meaning, not the implementation. | `idle_set` | `idle_workers` |
| N27 | Do not encode a negation. | `not_employed` | `is_employed` used as `!is_employed` |
| N28 | Pairs of opposites are fixed: `add/remove`, `insert/erase`, `begin/end`, `first/last`, `min/max`, `open/close`, `start/stop`, `credit/debit`, `hire/release`, `source/target`, `previous/next`, `before/after`. Never mix (`add`/`delete`, `start`/`end`). | | |

# Names: Quantities and Units
| Id | Rule | Example |
|---|---|---|
| N30 | Every number with a unit carries the unit as the **last** part of its name. | `hours_worked`, `fund_balance_hours`, `stock_units` |
| N31 | Mold: `<thing>_<qualifier>_<unit>`. The qualifier (`total`, `mean`, `max`, `min`, `target`, `previous`) goes right before the unit. | `work_week_max_hours`, `consumption_total_hours` |
| N32 | Rates: `<thing>_<unit>_per_<unit>`. | `price_hours_per_unit`, `consumption_units_per_hour` |
| N33 | Units in this project. Labor time and simulated time: `_hours` (one time step = one hour). Calendar spans only if they really are days or weeks: `_days`, `_weeks`. Physical amounts of a product: `_units`. | `labor_hours_per_unit`, `window_hours`, `order_units` |
| N34 | Parts of a whole in 0..1: `_share`. Never percent in code; if a value is 0..100 for display only, `_percent`. | `public_consumption_share` |
| N35 | Factors that are not a share (can exceed 1): `_factor`. Probabilities: `_probability`. | `productivity_factor`, `illness_probability` |
| N36 | Counts: `<things>_count`. Not `num_`, `n_`, `nr_` (`num_sales` vs `sales_num` is ambiguous). | `worker_count` |
| N37 | Positions in a container: `<thing>_index`. Identity: `<thing>_id`. Never mix the three. | `firm_index`, `firm_id`, `firm_count` |
| N38 | Ranges: half-open `[begin, end)` uses `begin/end`; closed `[first, last]` uses `first/last`. | `first_hour`, `last_hour` |
| N39 | A book term keeps its book name and has a glossary entry with its unit (`fic`: share 0..1). The book name wins over N34. | `fic` |
| N40 | When a strong unit type exists (`Hours`, `Units`), the type carries the unit and the suffix may go. Until then, the suffix is required. | `Hours hours_worked` |

> **Note:** Google has no rule on units, maps, ids or the glossary (N30–N56). No conflict.

# Names: Ids, Objects and Roles
| Id | Rule | Bad | Good |
|---|---|---|---|
| N41 | Name a variable after its _role_ when the code uses only that role (`Person& worker` in `hire`). When the code uses the object in multiple roles, the type name is fine (`Person& person`). | `Person& person`, `Firm * f` | `Person& worker`, `Firm& supplier`, `Firm& buyer` |
| N42 | A variable holding an id ends with `_id`. A variable holding the object does not. | `PersonId worker` | `PersonId worker_id`; `Person& worker` |
| N43 | Each kind of id is its own type or type alias. Use a `using` declaration to create the alias. | `int id` | `PersonId`, `FirmId`, `ProductId` |
| N44 | Parameters say which one when there are two of a kind. | `transfer(Firm&, Firm&)` | `transfer(Firm& source_firm, Firm& target_firm)` |
| N45 | Pointers and references are not marked in the name (`p_`, `_ptr`, `_ref`). Ownership is in the type (`std::unique_ptr`). | `firm_ptr` | `supplier` |

# Names: Collections and Maps
| Id | Rule | Example |
|---|---|---|
| N50 | Sequences and sets: plural of the element, with the role. | `workers`, `idle_workers`, `pending_orders` |
| N51 | Maps: `<value>_by_<key>`. Value singular when there is one per key, plural when there are several. | `price_by_product`, `workers_by_firm` |
| N52 | Maps keyed by id use the entity name, not `_id`, after `by_`. | `employer_by_worker` (key `PersonId`) |
| N53 | Map from a thing to a count or quantity: the value's name with its unit. (An _inventory_ i an exception: we assume that any object called an "inventory" is a map from a product to the quantity thereof held on hand.) | `consumption_hours_by_product` |
| N54 | Two keys: a struct key or a named type, not `x_by_y_by_z`. | `PriceTable` with `get_price_hours_per_unit(product, hour)` |
| N55 | No `std::pair`/`std::tuple` in interfaces: a struct with named fields. (Use of `std::pair` in iterating over a map is fine.) | `struct Quote { FirmId supplier_id; double price_hours_per_unit; };` |
| N56 | Loop variables over a collection use the singular role. | `for (const Person& worker : workers)` |

# Names: Booleans
| Id | Rule | Bad | Good |
|---|---|---|---|
| N60 | Booleans and predicates read as a yes/no question: `is_`, `has_`, `can_`, `should_`, `was_`. | `employed`, `check_stock()` | `is_employed`, `has_stock()` |
| N61 | Positive form only (N27). | `is_not_full`, `disable_logging` | `has_room`, `is_logging` |
| N62 | A predicate only answers: returns `bool`, changes nothing. | `is_valid()` that also fixes the value | `is_valid()` + `repair()` |
| N63 | No boolean parameters that switch behavior; use an enum or two functions. | `step(true)` | `step(StepMode::WARM_UP)` |

> **Note N63:** with N12b the example becomes `StepMode::kWarmUp`.

# Names: Functions
A function name is a promise. Each verb below has a contract; a function that breaks it gets another name.

| Id | Form | Promise |
|---|---|---|
| N70 | `get_<thing>()` | Cheap read of existing state. No side effects. `get_balance_hours()` |
| N71 | `compute_<thing>()` | Calculates from its inputs, may be costly, no side effects. `compute_fic(consumption)` |
| N72 | `find_<thing>()` | Lookup that may fail: returns `std::optional` or a null pointer, never throws for "not found". |
| N73 | `count_<things>()` | Returns a count. |
| N74 | `is_/has_/can_<...>()` | Predicate (N62). |
| N75 | `make_<thing>()` / `create_<thing>()` | Builds and returns a new object. `make_` for values, `create_` for entities with an id. |
| N76 | `set_<field>()` | Assigns that one field, nothing else. |
| N77 | `to_<type>()` | Conversion that builds a new value. |
| N78 | `load_/save_<thing>()` | File or network I/O. Only at the edge of the program, never in the model core. |
| N79 | `try_<action>()` | May not happen; returns `bool` or `std::optional` saying whether it did. |
| N80 | A verb that says what changes: `credit_work`, `hire`, `release`, `ship`, `record_sale`. Avoid vague catch-all terms: `process`, `handle`, `do`, `manage`, `perform`, `execute`. If no specific verb fits, the function does too much. If a function runs a sequence of actions, each delegated to another function, name it by a clear abstraction of the whole sequence: `recompute_prices`. If necessary, a name of the form `run_<process>` is acceptable. | |
| N81 | `on_<event>()` | Called by someone else when `<event>` happens. `on_hour_end()` |
| N82 | Units are in parameter names: `credit_work(PersonId worker_id, double hours_worked)`. | |

# Names: Types and Modules
| Id | Rule | Example |
|---|---|---|
| N90 | A type is a noun for what it **is**. A class that does one job is a noun for that job. | `CreditLedger`, `LaborAllocator` |
| N91 | Neutral, technical names. Words for institutions (`Office`, `Market`, `Bureau`, `Agency`, `Council`, `Fund`) only when the book names that institution; cite the section. | `LaborAllocator`, not `LabourOffice` |
| N92 | Role suffixes, used only with this meaning: `-Allocator` assigns a resource, `-Coordinator` matches parties, `-Ledger` records balances, `-Store` holds entities by id, `-Rule` is an exchangeable policy (interface), `-Recorder` writes output, `-Generator` creates the starting world. | |
| N93 | Suffixes that say nothing: `Manager`, `Handler`, `Processor`, `Helper`, `Util(s)`, `Service`, `Data`, `Info`, `Object`, `Impl`. | |
| N94 | Interfaces are named after the abstraction, implementations after what makes them different. | `AllocationRule`; `BusynessTransfers`, `RosteredWorkWeek` |
| N95 | If a one-sentence description of a type would need the word "and", split it (D1). | |

# Names: Time
| Id | Rule | Example |
|---|---|---|
| N100 | Simulated time is `sim_time`, in hours: `sim_time_hours` for a point, `<thing>_hours` for a duration. Labor time is `labor_hours` (N4). | `start_sim_time_hours`, `window_hours` |
| N101 | Values that belong to a period say so. | `hours_worked_this_week`, `hours_worked_previous_week` |
| N102 | `previous_` / `next_` for neighbors in a sequence; never `old`/`last` for that meaning (`last` is N38). | `previous_fic` |
| N103 | No `current_`, `now_`, `new_` when the value is just the value. | `fic`, not `current_fic` |

# Names: Process and Review
| Id | Rule |
|---|---|
| N130 | Naming is a process (Belshee): missing → nonsense → honest → honest and complete → does the right thing → intent → domain abstraction. A long honest name is a valid step; it shows what to split. |
| N131 | When a name needs "and", "or", "then", "maybe", split the thing (D1). |
| N132 | Renames are separate commits from behavior changes. |

Review checklist (cite the id):

1. Can I tell the unit? (N30)
2. Can I tell the role, not just the type? (N41)
3. Id, index or count, and which one? (N37, N42)
4. Map: what is the key, what is the value? (N51)
5. Does the verb keep its promise? (N70–N82)
6. Is the word the glossary's word? (N2, N3)
7. Any abbreviation, vague word or negation? (N21, N23, N27)
8. Would a newcomer guess it from the name alone? (N1)

# Design
| Id | Rule |
|---|---|
| D1 | One job per type and per function. Its one-sentence description has no "and". |
| D2 | One owner per quantity. A number (a price, the labor per unit, the FIC) is stored and written in one place; everyone else reads it. |
| D3 | No mutable global state and no singletons. A function gets what it uses as parameters. Global constants are fine (see above). |
| D4 | Rules from the book are pure functions where possible (`compute_fic(consumption)`), so a test can check them without building a world. |
| D6 | Saved state refers to entities by id, not by pointer. |
| D9 | Every rule of the model names its source: a book section with URL, anchor and access date, or "model choice". Never invent a source; an illustrative example is labeled as an example. |
| D10 | Module names follow N90–N95; adding an institution is a model change, not a refactor. |
| D11 | Same seed, same run. In the model, containers of entities are `Map` / `Set` (`header/Containers.h`, loop in insertion order), never `std::unordered_map` / `std::unordered_set` (loop in address order). `make same-seed` checks it. |

> **Note D3:** today `main` has singletons (`Society::get_instance()` 40 calls, `PriceController::get_instance()` 5,
> `Sim::get_instance()` 1), so D3 describes the target, not today.

# Writing Docs
| Id | Rule |
|---|---|
| W3 | A proposal shows **today** and **proposed** side by side. |
| W4 | Few words. Tables and diagrams over paragraphs. Cut every sentence that carries no information. |
| W5 | Citations: book, chapter, section, URL with anchor, access date. Example: GIC ch. VI §3, <https://www.marxists.org/subject/left-wing/gik/1930/06.htm#h3>, accessed 12 Oct 2026. |

# Glossary
Book: GIC, *Fundamental Principles of Communist Production and Distribution* (1930), English translation 1990, <https://www.marxists.org/subject/left-wing/gik/1930/index.htm>. Add an entry when a term enters the code.

| Code name <br />(Actual or Proposed) | Meaning | Unit | Book |
|---|---|---|---|
| `sim_time` | Simulated wall-clock time: one time step = one hour | hours | (Design feature of the simulation model) |
| `labor_hours` | Labor time; L: labor expended | hours | "labour-hours", ch. VI §3 |
| `means_of_production_hours` | P: means of production used up | hours | ch. VI §3 |
| `raw_materials_hours` | C: raw materials used up | hours | ch. VI §3 |
| `public_establishment` | Establishment for general social use, whose output is not sold to individuals | | "GSU (public) establishments", ch. VI §1, §3 |
| qualifier `public` (N31) | The same quantity for public establishments (subscript u): `labor_public_hours` | | $P_u$, $C_u$, $L_u$, ch. VI §3 |

# Sources
- Google C++ Style Guide, <https://google.github.io/styleguide/cppguide.html>, accessed 17 Oct 2026.
- Naming maps `values_by_key`: Eden Soft Labs, [VD12: Make the meanings of keys and values obvious](https://edensoftlabs.atlassian.net/wiki/spaces/edensoftlabs/pages/103842004/Make+the+Meanings+of+Keys+and+Values+Obvious+in+Map+Dictionary+Lookup+Types+VD12); S. Kaul, [Naming map variables](https://shivankaul.com/blog/naming-maps).
- Units in names: Linux, [Standard unit suffixes for property names](https://codex.ac6.fr/Linux/xref/Linux-v4.19/Documentation/devicetree/bindings/property-units.txt); pandaprosumer, [Unit system and conventions](https://pandaprosumer.readthedocs.io/en/stable/about/units.html).
- Verbs that keep their promise: Arnaoudova, Di Penta, Antoniol, "Linguistic antipatterns: what they are and how developers perceive them", Empirical Software Engineering 2016.
- Qualifiers at the end, `num` ambiguity, opposites: S. McConnell, *Code Complete* 2nd ed., ch. 11.
- Name molds and consistency: F. Hermans, *The Programmer's Brain*, ch. 8; Feitelson et al., [How developers choose names](https://arxiv.org/pdf/2103.07487).
- Naming as a process: A. Belshee, "Good naming is a process, not a single step".
- Booleans, no negatives: OpenStack API SIG, [naming guidelines, boolean fields](https://specs.openstack.org/openstack/api-sig/guidelines/naming.html#boolean-fields).
