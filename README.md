# SIA — Smart Integrated Academic System

> Developed by **jall dev** · [GitHub](https://github.com/jallyesim)

A modular command-line academic management system built with **C++14** and **SQLite**. SIA manages student records, courses, grades, searching, sorting, and academic analytics through a relational database.

The project emphasizes modular architecture, manual algorithm implementation, prepared SQL statements, database integrity, and transparent testing documentation.

## Features

- **Student Management** — Create, read, update, and delete student records.
- **Course Management** — Manage academic course records.
- **Grade Management** — Store and manage student grades.
- **Relational Database** — SQLite with primary keys, foreign keys, cascading deletes, `CHECK`, and `UNIQUE` constraints.
- **Prepared Statements** — Parameterized SQL queries for repository operations.
- **Searching Algorithms** — Manual Linear Search and Binary Search.
- **Sorting Algorithms** — Manual Bubble Sort, Selection Sort, and Merge Sort.
- **Academic Analytics** — Average grades, grade distribution (A–E), rankings with ties, and averages per course.
- **Input Validation** — Input validation and database error handling.
- **Database Backup & Restore** — Uses the SQLite Online Backup API.
- **Documentation** — Architecture, database design, pseudocode, flowcharts, and testing documentation.

## Technology Stack

| Component | Technology |
|---|---|
| Programming Language | C++14 |
| Database | SQLite 3.55.0 |
| Compiler | GCC / TDM-GCC 4.9.2 |
| Build System | GNU Make / PowerShell |
| Database Access | SQLite C API |
| Testing | C++ test binaries and Python SQLite verification |

## Architecture

SIA is organized into modular components that separate application coordination, database access, data models, and academic operations.

Main modules:

- `db` — Database connection, statements, errors, transactions, and backup.
- `models` — Student, course, and grade data structures.
- `repository` — Database CRUD operations.
- `algorithms` — Manual searching and sorting implementations.
- `analytics` — Academic calculations and rankings.
- `service` — Application-level coordination and validation.
- `util` — Input validation utilities.
- `main` — Command-line interface and application entry point.

The application uses SQLite as its primary data store.

See [Architecture Documentation](docs/01_architecture.md) for the detailed design.

## Project Structure

```text
SIA/
├── include/          # Public headers organized by module
├── src/              # C++ source implementations
├── sql/              # Database schema and seed data
├── tests/            # Unit and integration test sources
├── third_party/      # Vendored SQLite amalgamation
├── docs/             # Technical documentation and audits
├── Makefile
├── build.ps1
└── README.md
```

Build artifacts and local development tools are excluded from version control.

## Requirements

- GCC-compatible C++ compiler.
- GNU Make (for Makefile commands).
- PowerShell (for the alternative build script).
- Windows environment for the documented `.exe` workflow.

The default language standard is **C++14** (`-std=c++1y`) to support the project's TDM-GCC 4.9.2 toolchain. Modern compilers can use C++17.

## Build

### Using GNU Make

```powershell
make
make CXXSTD=c++17
make tests
make run-tests
```

The default build uses C++14. The C++17 override requires a compiler that supports it.

### Using PowerShell

If GNU Make is unavailable in `PATH`, use:

```powershell
.\build.ps1 -Target all
.\build.ps1 -Target all -Standard c++17
.\build.ps1 -Target tests
```

The build script falls back to C++14 when C++17 is requested on GCC 4.x.

## Running

Run the application from the project root so the SQL file paths resolve correctly.

```powershell
.\build\sia.exe sia.db
```

Example CLI session:

```text
sia> schema
sia> seed
sia> mahasiswa lihat nim merge
sia> mahasiswa cari 20230003 binary
sia> nilai tambah
sia> analitik ranking
sia> backup build/cadangan.db
sia> restore build/cadangan.db
sia> keluar
```

Use `help` inside the application to see the available commands.

## Testing & Verification

The project includes four C++ test binaries:

| Test | Coverage |
|---|---|
| `test_algorithms` | Searching and sorting algorithms |
| `test_analytics` | Academic analytics and ranking |
| `test_db` | Database operations and constraints |
| `test_cli_args` | Positional CLI argument parsing |

Additional verification includes:

- SQLite schema and constraints checked using Python SQLite 3.49.1.
- Full application compilation and linking.
- Compilation and linking of all four test binaries.
- Header dependency rebuild verification using `-MMD -MP`.

### Current Verification Status

**Compilation and linking succeeded. Runtime testing remains incomplete.**

Execution of newly built `.exe` files is blocked by the WDAC / Device Guard policy on the development machine. Therefore, the four test binaries and end-to-end CLI workflow have not yet been executed.

This distinction is intentional: successful compilation does not prove runtime correctness.

For detailed results and outstanding tests, see:

- [Testing Documentation](docs/05_testing.md)
- [Implementation & Verification Status](docs/09_status.md)
- [Environment Audit](docs/00_environment_audit.md)

## Documentation

| Document | Description |
|---|---|
| [Environment Audit](docs/00_environment_audit.md) | Development environment and toolchain audit |
| [Architecture](docs/01_architecture.md) | Modular architecture and component design |
| [Database Design](docs/02_database_design.md) | Relational database design |
| [Pseudocode](docs/03_pseudocode.md) | Algorithm and application pseudocode |
| [Flowcharts](docs/04_flowcharts.md) | Application flowcharts |
| [Testing](docs/05_testing.md) | Test cases and execution status |
| [Implementation Status](docs/09_status.md) | Feature implementation and verification status |
| [Final Audit](docs/10_final_audit.md) | Final technical audit |

## Project Status

SIA has completed its documented implementation and compilation phase. Runtime verification remains an outstanding task on a machine where execution of the compiled binaries is permitted.

The project is maintained with an emphasis on preserving its existing architecture, documenting technical decisions, and verifying behavior before claiming completion.
