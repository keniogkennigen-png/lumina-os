# Contributing to LuminaOS

Thank you for your interest in contributing to LuminaOS! This document provides guidelines and instructions for contributing to the project.

## Table of Contents

1. [Getting Started](#getting-started)
2. [Development Environment](#development-environment)
3. [Coding Standards](#coding-standards)
4. [Git Workflow](#git-workflow)
5. [Pull Request Process](#pull-request-process)
6. [Testing](#testing)
7. [Documentation](#documentation)
8. [Community](#community)

## Getting Started

Before contributing, please take time to understand the project scope and architecture. Review the README.md for an overview of LuminaOS, explore the codebase structure, and read relevant documentation in the docs/ directory. Understanding the project helps ensure contributions align with the overall design goals and coding conventions.

First-time contributors should start by exploring the issue tracker for issues labeled "good first issue" or "help wanted." These issues are specifically chosen as accessible entry points for new contributors. Comment on the issue to express interest and ask any clarifying questions before beginning work. This coordination prevents duplicated effort and ensures your contribution addresses the need effectively.

## Development Environment

### Required Tools

Building LuminaOS requires a Linux development environment with the following tools installed:

- GCC and G++ compilers
- GNU Make
- Git version control
- Bison and Flex parser generators
- NASM assembler
- GNU Binutils
- QEMU emulator for testing
- x86_64-elf cross-compiler toolchain

### Setting Up the Toolchain

The LuminaOS project provides a pre-built cross-compiler toolchain:

```bash
git clone https://github.com/lumina-os/x86_64-elf-toolchain.git
cd x86_64-elf-toolchain
./build.sh
export PATH=$PATH:$HOME/x86_64-elf/bin
```

Alternatively, you can build the toolchain manually following instructions in the wiki.

### Building the Project

After setting up the development environment:

```bash
git clone https://github.com/lumina-os/lumina-os.git
cd lumina-os
make -j$(nproc)
make qemu  # Run in QEMU emulator
```

## Coding Standards

### C Programming Conventions

LuminaOS is written in C following these conventions:

- **Indentation:** Use 4 spaces for indentation (no tabs)
- **Line Length:** Limit lines to 100 characters where practical
- **Naming:** Use descriptive names with lowercase and underscores (snake_case) for variables and functions, uppercase for constants
- **Comments:** Use Doxygen-style comments for functions and complex logic
- **Braces:** Place opening braces on the same line as control statements

### Example

```c
/**
 * Initialize a new process control block.
 * 
 * @param pid The process ID to assign
 * @param name The process name
 * @return Pointer to the new PCB, or NULL on failure
 */
process_control_block_t* process_create(pid_t pid, const char* name)
{
    process_control_block_t* pcb = kmalloc(sizeof(process_control_block_t));
    if (pcb == NULL) {
        return NULL;
    }
    
    pcb->pid = pid;
    strncpy(pcb->name, name, PROCESS_NAME_MAX - 1);
    pcb->state = PROCESS_STATE_NEW;
    pcb->priority = PRIORITY_NORMAL;
    
    list_init(&pcb->children);
    list_init(&pcb->open_files);
    
    return pcb;
}
```

### Kernel Code Specifics

Kernel code requires additional care due to the privileged execution context:

- Never call user-space functions from kernel context
- Check all pointer arguments for NULL before dereferencing
- Use appropriate locking for concurrent access to shared data
- Avoid floating-point operations in the kernel
- Keep interrupt handlers as short as possible

### User-Space Code

User-space code should handle errors gracefully, validate all inputs, and provide useful error messages. Follow POSIX conventions for system calls and library functions where applicable.

## Git Workflow

### Branch Naming

Use descriptive branch names following these patterns:

- `feature/descriptive-name` for new features
- `bugfix/issue-description` for bug fixes
- `docs/documentation-topic` for documentation improvements
- `refactor/component-or-function` for code refactoring
- `test/test-description` for adding or improving tests

### Commit Messages

Write clear, descriptive commit messages:

- Use the imperative mood ("Add feature" not "Added feature")
- Keep the first line under 72 characters
- Explain what changed and why, not how
- Reference issue numbers in the body when applicable

Example commit message:

```
memory: Fix page table leak in process fork

The fork() implementation did not properly duplicate page table
references when creating a child process, causing memory leaks
in the kernel page table structures.

This fix ensures that copy_page_table() properly allocates new
page directory and page table structures for the child process.

Fixes #42
```

### Pull Request Process

1. **Create a Feature Branch:** Create a new branch from main for your changes
2. **Make Changes:** Implement your changes following coding standards
3. **Test Thoroughly:** Verify your changes compile and function correctly
4. **Update Documentation:** Add or update documentation for your changes
5. **Submit PR:** Create a pull request with a clear description
6. **Address Feedback:** Respond to review comments and make requested changes
7. **Merge:** Once approved, a maintainer will merge your changes

### Pull Request Requirements

Pull requests should:

- Compile successfully with the project's build system
- Include tests for new functionality
- Update documentation as needed
- Not break existing functionality
- Follow the coding conventions established in the codebase
- Have a clear description of the changes and their purpose

## Testing

### Building and Running Tests

Before submitting changes, verify the build completes successfully:

```bash
make clean
make -j$(nproc)
```

Test your changes in QEMU:

```bash
make qemu
```

Manually verify the affected functionality works correctly. For driver changes, test on real hardware when possible.

### Test Coverage

New features should include appropriate tests. At minimum:

- Unit tests for new library functions
- Integration tests for new system calls or kernel features
- Manual testing procedures documented in the pull request

## Documentation

### Code Documentation

All public APIs, complex functions, and non-obvious code should include documentation:

- Use Doxygen-style comments for functions
- Document function parameters and return values
- Explain complex algorithms and logic
- Note any side effects or important considerations

### Project Documentation

Improvements to user-facing documentation are welcome:

- Update README.md for new features
- Expand the docs/ directory with new guides
- Fix typos, clarify explanations, and improve examples
- Add examples and tutorials for new developers

## Community

### Communication

- **Issue Tracker:** Report bugs and request features
- **Discussions:** Ask questions and share ideas
- **Pull Requests:** Submit code changes for review

### Code of Conduct

Be respectful and constructive in all interactions. Focus on the technical content of discussions and avoid personal criticisms. Help new contributors learn and grow within the project.

## Recognition

Contributors are recognized in the CONTRIBUTORS file. Significant contributions may be invited to become project maintainers.

---

*This contributing guide is inspired by best practices from successful open source projects.*
