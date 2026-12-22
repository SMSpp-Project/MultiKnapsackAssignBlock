# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- the 4020 instances of Martello and Monaci, in the seven sets of their
  paper, are the format `inp` of the data in the GitLab Package Registry,
  which CMake downloads into `data/inp` when a test needs them

- the surrogate formulation of Lalonde, Cote and Gendron (INFORMS Journal
  on Computing, 2022), chosen by `set_structure()` out of the
  `f_structure_Configuration` of the BlockConfig (a
  `SimpleConfiguration<int>` with value 1): the profits go on variables
  t_j, those of a last `BinaryKnapsackBlock` over all the items with
  capacity the sum of these of the knapsacks, linked to the x by the
  "select" constraints t_j <= sum_i x_ij, so that the Lagrangian dual is
  stronger; `get_surrogate()` and `get_t()` give its sub-Block and its t

- the option `-ky` of `data/generate`, which draws the instances by the
  scheme of Kataoka and Yamada (EJOR, 2014), as described by Martello and
  Monaci (Omega, 2020): classes of n / r consecutive items, their weakly and
  strongly correlated and binary profits, and the capacities rounded down

- `get_R3_Block()` gives an identical copy of the MultiKnapsackAssignBlock,
  whose sub-Block are the copies of its own, and `map_back_solution()` /
  `map_forward_solution()` write the solution of one into the other

### Changed

- the makefiles give the shared library of the module by default, a DLL on
  Windows, as CMake does, and its objects with `SMSppSTATIC` [see
  `lib/makefile-shared` of SMS++]

- the library is kept in whoever links it by a source that calls its
  `SMSpp_force_load_` function, the tests and the tools take the static
  libraries whole by the `WHOLE_ARCHIVE` feature of CMake and copy the DLLs
  next to them only where there are any, and the installed run-time path is
  the one of `smspp_install_rpath()`, with no test on the system or on the
  compiler [see `SMSppModule.cmake` of SMS++]; CMake 3.24 or later is needed

### Fixed

- `MultiKnapsackAssignBlock` keeps in view
  `Block::load( const std::string & , char )`, which its `load()` from
  memory hid

## [0.3.0] - 2026-11-16


### Fixed

- the installed module `smspp.multiknapsackassignblock` could not be
  imported, since its package gave the interface of the module the target of
  the library by its name in the build tree, which an installed package does
  not have

## [0.2.0] - 2026-11-03

### Added

- the makefiles build the C++20 module `smspp.multiknapsackassignblock`
  when `SMSppMOD` is not empty (e.g., `make SMSppMOD=1`), with clang++ 16
  or later [see `lib/makefile-mod` of SMS++]

- the C++20 module `smspp.multiknapsackassignblock`
  (`src/MultiKnapsackAssignBlock.cppm`), which exports every name that the
  headers declare at namespace scope and re-exports
  `smspp.binaryknapsackblock`, so that a source file can write `import
  smspp.multiknapsackassignblock;` in place of the `#include` of the
  headers; it is built with the CMake option `SMSpp_BUILD_MODULE`, as the
  target `SMS++::MultiKnapsackAssignBlock_module`

### Changed

- the README points to the installation guide of the wiki
  (Installing-SMS++) for the channels that distribute SMS++

- the pipeline builds the module also with its makefiles, after CMake, and
  runs on a change of the makefiles too [see `ci/makefile` of the umbrella]

- `SMSpp_BUILD_MODULE` no longer stops the configuration when the C++20
  module cannot be built, i.e., with a CMake older than 3.28, a generator
  other than Ninja or Visual Studio, a compiler other than Clang 16 (with
  `clang-scan-deps`) or MSVC 19.34, or a module it imports that is not
  there: the option is turned off with a warning that says why, and the
  build goes on with the headers [see `cmake/CheckModule.cmake` of SMS++]

- the instances of `data/` are downloaded and extracted by the targets
  `download_mkab_<fmt>` and `extract_mkab_<fmt>`, written as in every
  module that keeps its instances in the Package Registry, and the marker
  of the extraction carries the format in its name, so that a tree
  extracted before extracts once more

### Fixed

- on Windows, the executables that copy their DLLs next to themselves
  are linked one at a time (a job pool of Ninja), since two copies of the
  same DLL into one directory collided (e.g., with the clang++ of MSYS2)

- with the compilers of MinGW (MSYS2) the target asks whoever links it
  for the symbol that forces the module in, as with MSVC and on macOS:
  the linker imports a DLL only for the symbols asked for, so that a
  program that used none had the module left out and its classes
  missing from the factory

- the makefiles of the tests and of the tools build also with g++: they
  take the option that stops at the first error and the one of the
  debugging information, which clang++ and g++ spell differently
  (`-ferror-limit=1` and `-glldb` against `-fmax-errors=1` and `-ggdb`),
  from `SMSppSWERR` and `SMSppSWDBG` of `lib/makefile-OS` of SMS++

## [0.1.0] - 2026-10-09

### Added

- the module has the layout, the build files and the CI of ModuleTemplate,
  and builds with CMake as well as with the makefiles, which now include
  BinaryKnapsackBlock

- `get_knapsack()`, the sub-Block of a knapsack and a class, and
  `get_Classes()`

- the instances in `data/txt`, out of the generator `data/generate`, which
  CMake downloads from the GitLab Package Registry (target
  `extract_mkab_txt`)

- the unit test `MultiKnapsackAssignBlock_unit_test`, on the SMS++ core and
  BinaryKnapsackBlock alone

### Fixed

- `generate_abstract_constraints()` generates the Variable of the sub-Block
  before using them, and issues no Modification

- `load()` and `deserialize()` discard the previous instance also when it
  has no items, and `print()` honours its verbosity

- `get_x()` and `get_y()` return the value of the Variable, which need not be
  integer, and find the position of an item among these of its class in
  constant time

- the classes are written to netCDF as unsigned integers, and read from any
  integer or floating point type

[Unreleased]: https://gitlab.com/smspp/multiknapsackassignblock/-/compare/0.3.0...develop
[0.3.0]: https://gitlab.com/smspp/multiknapsackassignblock/-/compare/0.2.0...0.3.0
[0.2.0]: https://gitlab.com/smspp/multiknapsackassignblock/-/compare/0.1.0...0.2.0
[0.1.0]: https://gitlab.com/smspp/multiknapsackassignblock/-/tags/0.1.0
