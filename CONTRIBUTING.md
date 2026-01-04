Style and collaboration preferences (assistant + project)
-------------------------------------------------------

Language and documentation
- All public-facing files, comments and documentation must be written in English.
- No Polish comments or file names in tracked files.

General style (functional C-style preference)
- Project prefers functional style (procedural). Use free functions and small structs; avoid deep OOP hierarchies.
- Small classes/structs permitted for grouping data, but do not create large "service classes" that hide all logic.

Naming conventions
- Use consistent mixed snake/camel style for identifiers (example conventions below).
- Do NOT start any identifier with an underscore.
- Function names: Uppercase first letter + words separated by underscore, e.g. `Server_start()`.
- Structs / Classes: PascalCase with underscores between words, e.g. `Http_Server_Config`.
- Variables: lower_case (start with lowercase), e.g. `some_metric_ms`.
- Macros: UPPER_CASE_WITH_UNDERSCORES, e.g. `INT_MAX`.
- Template parameters: prefix with `t_param`, e.g. `template<typename t_paramKey>`.
- Do not use names beginning with `_` (leading underscore reserved by implementation).

Code style rules
- Use `//` for comments only; avoid `/* ... */` block comments.
- Use `#pragma once` include guards in headers.
- Never use `using namespace` in header (`.hpp`) files; prefer explicit `std::` or `namespace my { ... }`.
- Always use braces `{}` for all blocks, even one-line blocks.
- Avoid macros where possible; prefer inline functions, constexpr and templates.
- Do not include project/local headers with angle brackets (`<>`); use `#include "..."` for local headers and `#include <...>` only for system/third-party headers.
- Avoid OS-specific libraries in shared code. If platform-specific code is required, isolate it behind small, well-documented adapters.

Types, templates and operators
- Use correct integer types (`size_t`, `int`, `long`, `long long`, or `auto`) per context; prefer exact types where semantic matters.
- Embrace templates; prefer generic solutions over repetition.
- Follow Rule of Zero / Rule of Five guidance: defaulted operations unless explicit resource management required.
- Overload operators only when semantics are natural (e.g. `operator+` for concatenation). Never overload exotic operators (~, %, comma).
- Provide stream operators (`operator<<`) as non-member functions for textual output.
- Prefer explicit conversions (`explicit operator int()`), avoid implicit conversions.

Namespaces and includes
- Always put code inside project namespaces; avoid polluting global namespace.
- Header files: minimal includes; prefer forward declarations when possible.

Logging, metrics and tests
- Keep code clear and testable: small functions and pure logic where possible.
- Document side effects and thread-safety in comments above functions.
- Tests and CI must run without manual intervention.

Collaboration and non-action policy
- I will not modify repository files, create commits or push changes without your explicit permission.
- Provide exact file path(s) and desired change, acceptance criteria and environment details when you request a change.
- After I prepare a patch/file I will ask: "OK, commit?" — only then will I (if asked) create a commit patch or suggest the exact git commands.

Quick checklist for PRs
- English-only comments and docs.
- Conforms to naming rules.
- No leading underscores in new identifiers.
- No `using namespace` in headers.
- All new behavior covered by tests or a test plan.
- CI-friendly: builds with CMake + Ninja on Linux.
- Never commit anything and never ask to save or commit changes.
