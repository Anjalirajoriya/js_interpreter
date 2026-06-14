# ⚡ JS Interpreter

> A JavaScript Interpreter built from scratch in **C++17**, featuring a custom Lexer, Parser, Abstract Syntax Tree (AST), and Tree-Walk Interpreter — with zero external dependencies.

![C++](https://img.shields.io/badge/C%2B%2B-17-blue)
![License](https://img.shields.io/badge/License-MIT-green)
![Status](https://img.shields.io/badge/Status-Active-success)
![Build](https://img.shields.io/badge/Build-Passing-brightgreen)

---

## 📖 Overview

JS Interpreter is a lightweight JavaScript execution engine implemented entirely in C++17. The project demonstrates core compiler and interpreter concepts, including lexical analysis, parsing, AST generation, scope management, and runtime evaluation.

This interpreter supports a large subset of JavaScript syntax and built-in functionality while maintaining a clean and modular architecture.

---

## ✨ Features

### 🔹 Language Support

- Variable declarations (`let`, `const`, `var`)
- Primitive data types
  - Number
  - String
  - Boolean
  - Null
  - Undefined
- Arrays
- Objects
- Functions
- Closures
- Recursion
- Type coercion
- `typeof` operator

### 🔹 Operators

#### Arithmetic
```js
+  -  *  /  %  **
```

#### Comparison
```js
==  !=  ===  !==  <  >  <=  >=
```

#### Logical
```js
&&  ||  !
```

#### Assignment
```js
=  +=  -=  *=  /=  %=
```

#### Other
```js
++  --  ? :  ...
```

---

### 🔹 Control Flow

- if / else if / else
- while
- do...while
- for
- for...of
- for...in
- switch / case / default
- break
- continue

---

### 🔹 Functions

- Function declarations
- Function expressions
- Arrow functions
- Rest parameters
- Callback functions
- Function hoisting
- Lexical scoping
- Closures

---

### 🔹 Array Methods

```js
push()
pop()
shift()
unshift()
reverse()
sort()
join()
indexOf()
includes()
slice()
splice()
concat()
map()
filter()
reduce()
find()
findIndex()
some()
every()
forEach()
flat()
fill()
```

---

### 🔹 String Methods

```js
toUpperCase()
toLowerCase()
trim()
trimStart()
trimEnd()
split()
slice()
substring()
indexOf()
lastIndexOf()
includes()
startsWith()
endsWith()
replace()
replaceAll()
repeat()
padStart()
padEnd()
charAt()
charCodeAt()
concat()
```

---

### 🔹 Built-in Objects

#### Math

```js
Math.floor()
Math.ceil()
Math.round()
Math.abs()
Math.sqrt()
Math.pow()
Math.max()
Math.min()
Math.log()
Math.sin()
Math.cos()
Math.trunc()
Math.random()
Math.PI
Math.E
```

#### Console

```js
console.log()
console.error()
```

#### Global Functions

```js
parseInt()
parseFloat()
isNaN()
isFinite()
Number()
String()
Boolean()
Array()
```

---

## 🏗️ Architecture

```text
JavaScript Source Code
          │
          ▼
      Lexer
(Token Generation)
          │
          ▼
      Parser
(AST Construction)
          │
          ▼
    Interpreter
(Runtime Evaluation)
          │
          ▼
      Output
```

---

## 📂 Project Structure

```text
.
├── lexer.h
├── parser.h
├── ast.h
├── value.h
├── interpreter.h
└── main.cpp
```

| File | Description |
|--------|-------------|
| lexer.h | Converts source code into tokens |
| parser.h | Parses tokens into an AST |
| ast.h | Defines AST node structures |
| value.h | Runtime values and environments |
| interpreter.h | Tree-walk interpreter implementation |
| main.cpp | Application entry point |

---

## 🚀 Getting Started

### Prerequisites

- C++17 compatible compiler
- g++

### Build

```bash
g++ -std=c++17 -O2 -o jsrun main.cpp
```

### Run

```bash
./jsrun
```

---

## 🧪 Example

### Input

```javascript
function factorial(n) {
    if (n <= 1) return 1;
    return n * factorial(n - 1);
}

console.log(factorial(5));
```

### Output

```text
120
```

---

## ✅ Supported JavaScript Features

| Category | Status |
|-----------|---------|
| Variables | ✅ |
| Functions | ✅ |
| Arrays | ✅ |
| Objects | ✅ |
| Closures | ✅ |
| Arrow Functions | ✅ |
| Loops | ✅ |
| Conditionals | ✅ |
| Recursion | ✅ |
| Array Methods | ✅ |
| String Methods | ✅ |
| Built-in Objects | ✅ |

---

## 🎯 Learning Objectives

This project demonstrates:

- Compiler fundamentals
- Lexical analysis
- Parsing techniques
- AST construction
- Runtime environments
- Scope chains
- Function execution
- Tree-walk interpretation

---

## 📊 Project Highlights

- Built entirely in **C++17**
- No third-party libraries
- Custom Lexer and Parser
- AST-based execution
- Environment and scope management
- JavaScript-inspired runtime
- Modern JavaScript feature support

---

## 🤝 Contributing

Contributions are welcome.

1. Fork the repository
2. Create a feature branch

```bash
git checkout -b feature-name
```

3. Commit your changes

```bash
git commit -m "Add feature"
```

4. Push to GitHub

```bash
git push origin feature-name
```

5. Open a Pull Request

---

