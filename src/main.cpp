// ==================================================
// DEV CHECKER 1.5.6
// Windows Edition - C++17
// Nebula Verse Studios
// ==================================================

#include <cstdlib>
#include <cctype>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <system_error>
#include <limits>

#ifdef _WIN32
#include <windows.h>
#endif

namespace fs = std::filesystem;

// ==================================================
// GLOBAL REPORT SYSTEM
// ==================================================

int g_passed = 0;
int g_failed = 0;
int g_missing = 0;
bool g_detectionOnly = false;

void heading(const std::string& text);

void resetReport() {
    g_passed = 0;
    g_failed = 0;
    g_missing = 0;
    g_detectionOnly = false;
}

void result(const std::string& name, bool okay) {
    if (okay)
        ++g_passed;
    else
        ++g_failed;

    std::cout << (okay ? "[PASS] " : "[FAIL] ")
              << name << '\n';
}

void missing(const std::string& name) {
    ++g_missing;
    std::cout << "[NOT FOUND] " << name << '\n';
}

void showFinalReport() {
    heading("FINAL DIAGNOSTIC REPORT");

    std::cout << "Successful checks : " << g_passed << '\n';
    std::cout << "Failed checks     : " << g_failed << '\n';
    std::cout << "Missing tools     : " << g_missing << '\n';

    std::cout << "\nEnvironment status: ";

    if (g_passed == 0) {
        std::cout << "NOT READY\n";
    }
    else if (g_failed > 0 || g_missing > 0 || g_detectionOnly) {
        std::cout << "PARTIALLY READY\n";
    }
    else {
        std::cout << "READY\n";
    }

    std::cout << "\nDiagnostic completed.\n";
}

// ==================================================
// TEMPORARY WORKSPACE
// ==================================================

struct TestWorkspace {
    fs::path path;
    bool ready = false;

    TestWorkspace() {
        std::error_code ec;
        fs::path base;

        if (const char* temp = std::getenv("TEMP"); temp && *temp)
            base = temp;
        else if (const char* tmp = std::getenv("TMP"); tmp && *tmp)
            base = tmp;

        if (base.empty() || !fs::exists(base, ec) || ec)
            return;

        const auto stamp =
            std::chrono::high_resolution_clock::now()
            .time_since_epoch().count();

        path = base / ("DevChecker_156_" + std::to_string(stamp));

        if (fs::create_directories(path, ec) && !ec)
            ready = true;
    }

    ~TestWorkspace() {
        if (ready) {
            std::error_code ec;
            fs::remove_all(path, ec);
        }
    }

    TestWorkspace(const TestWorkspace&) = delete;
    TestWorkspace& operator=(const TestWorkspace&) = delete;
};

// ==================================================
// GENERAL HELPERS
// ==================================================

std::string quote(const fs::path& p) {
    return "\"" + p.string() + "\"";
}

std::string lowerCase(std::string value) {
    for (char& ch : value)
        ch = static_cast<char>(
            std::tolower(static_cast<unsigned char>(ch)));

    return value;
}

std::string trimInput(std::string value) {
    const std::string whitespace = " \t\n\r";

    const size_t first = value.find_first_not_of(whitespace);

    if (first == std::string::npos)
        return "";

    const size_t last = value.find_last_not_of(whitespace);

    return value.substr(first, last - first + 1);
}

bool writeFile(const fs::path& path, const std::string& contents) {
    std::ofstream file(path, std::ios::binary);

    if (!file)
        return false;

    file << contents;
    file.flush();

    const bool okay = static_cast<bool>(file);

    file.close();

    return okay && !file.fail();
}

bool commandExists(const std::string& command) {
    return std::system(
        ("where " + command + " >nul 2>&1").c_str()
    ) == 0;
}

bool runCommand(const std::string& command) {
    return std::system(command.c_str()) == 0;
}

void heading(const std::string& text) {
    std::cout << "\n==================================================\n";
    std::cout << " " << text << "\n";
    std::cout << "==================================================\n";
}

void versionHint(const std::string& tool,
                  const std::string& argument) {
    std::cout << "  Version information:\n";

    if (!runCommand(tool + " " + argument))
        std::cout << "  Version command returned an error.\n";
}

// ==================================================
// COMPILATION AND EXECUTION
// ==================================================

bool compileAndRun(
    const std::string& label,
    const std::string& compileCommand,
    const std::string& runCommandLine,
    const fs::path& expectedOutput
) {
    std::error_code ec;
    fs::remove(expectedOutput, ec);

    std::cout << "\n[" << label << "] Compiling...\n";

    if (!runCommand(compileCommand)) {
        result(label + " compilation", false);
        return false;
    }

    result(label + " compilation", true);

    std::cout << "[" << label << "] Running test program...\n";

    const bool ran = runCommand(runCommandLine);

    result(label + " execution", ran);

    return ran;
}

// ==================================================
// C++ TEST
// ==================================================

void testCppCompiler(
    const fs::path& dir,
    const std::string& compiler,
    const std::string& label,
    bool msvc = false
) {
    const fs::path source = dir / (label + "_test.cpp");
    const fs::path exe = dir / (label + "_test.exe");
    const fs::path obj = dir / (label + "_test.obj");

    const std::string code =
        "#include <iostream>\n"
        "int main() { std::cout << \"C++ works!\\\\n\"; return 0; }\n";

    if (!writeFile(source, code)) {
        result(label + " test-file creation", false);
        return;
    }

    std::string compile;

    if (msvc) {
        compile =
            compiler + " /nologo /EHsc " +
            quote(source) +
            " /Fe:" + quote(exe) +
            " /Fo:" + quote(obj) +
            " /link /OUT:" + quote(exe);
    }
    else {
        compile =
            compiler + " " + quote(source) +
            " -o " + quote(exe);
    }

    compileAndRun(label, compile, quote(exe), exe);
}

// ==================================================
// C TEST
// ==================================================

void testCCompiler(
    const fs::path& dir,
    const std::string& compiler,
    const std::string& label,
    bool msvc = false
) {
    const fs::path source = dir / (label + "_test.c");
    const fs::path exe = dir / (label + "_test.exe");
    const fs::path obj = dir / (label + "_test.obj");

    const std::string code =
        "#include <stdio.h>\n"
        "int main(void) { puts(\"C works!\"); return 0; }\n";

    if (!writeFile(source, code)) {
        result(label + " test-file creation", false);
        return;
    }

    std::string compile;

    if (msvc) {
        compile =
            compiler + " /nologo " +
            quote(source) +
            " /Fe:" + quote(exe) +
            " /Fo:" + quote(obj) +
            " /link /OUT:" + quote(exe);
    }
    else {
        compile =
            compiler + " " + quote(source) +
            " -o " + quote(exe);
    }

    compileAndRun(label, compile, quote(exe), exe);
}

// ==================================================
// C / C++ COMPILERS
// ==================================================

void checkCppAndC(const fs::path& dir) {
    heading("C / C++ COMPILERS");

    bool foundCpp = false;

    if (commandExists("g++")) {
        foundCpp = true;
        std::cout << "\nG++ detected.\n";
        versionHint("g++", "--version");
        testCppCompiler(dir, "g++", "GCC_CXX");
    }

    if (commandExists("clang++")) {
        foundCpp = true;
        std::cout << "\nClang++ detected.\n";
        versionHint("clang++", "--version");
        testCppCompiler(dir, "clang++", "Clang_CXX");
    }

    if (commandExists("cl")) {
        foundCpp = true;
        std::cout << "\nMSVC detected.\n";
        versionHint("cl", "");
        testCppCompiler(dir, "cl", "MSVC_CXX", true);
    }

    if (!foundCpp)
        missing("C++ compiler (G++, Clang++, or MSVC)");

    bool foundC = false;

    if (commandExists("gcc")) {
        foundC = true;
        std::cout << "\nGCC C compiler detected.\n";
        versionHint("gcc", "--version");
        testCCompiler(dir, "gcc", "GCC_C");
    }

    if (commandExists("clang")) {
        foundC = true;
        std::cout << "\nClang C compiler detected.\n";
        versionHint("clang", "--version");
        testCCompiler(dir, "clang", "Clang_C");
    }

    if (commandExists("cl")) {
        foundC = true;
        testCCompiler(dir, "cl", "MSVC_C", true);
    }

    if (!foundC)
        missing("C compiler (GCC, Clang, or MSVC)");
}

// ==================================================
// PYTHON
// ==================================================

void checkPython(const fs::path& dir) {
    heading("PYTHON");

    std::string interpreter;

    if (commandExists("python"))
        interpreter = "python";
    else if (commandExists("py"))
        interpreter = "py";
    else if (commandExists("python3"))
        interpreter = "python3";

    if (interpreter.empty()) {
        missing("Python");
        return;
    }

    versionHint(interpreter, "--version");

    const fs::path source = dir / "python_test.py";

    if (!writeFile(source, "print('Python works!')\n")) {
        result("Python test-file creation", false);
        return;
    }

    result(
        "Python execution",
        runCommand(interpreter + " " + quote(source))
    );
}

// ==================================================
// RUST
// ==================================================

void checkRust(const fs::path& dir) {
    heading("RUST");

    if (!commandExists("rustc")) {
        missing("rustc");
        return;
    }

    versionHint("rustc", "--version");

    const fs::path source = dir / "rust_test.rs";
    const fs::path exe = dir / "rust_test.exe";

    if (!writeFile(
        source,
        "fn main() { println!(\"Rust works!\"); }\n"
    )) {
        result("Rust test-file creation", false);
        return;
    }

    compileAndRun(
        "Rust",
        "rustc " + quote(source) + " -o " + quote(exe),
        quote(exe),
        exe
    );
}

// ==================================================
// JAVA
// ==================================================

void checkJava(const fs::path& dir) {
    heading("JAVA");

    if (!commandExists("javac") || !commandExists("java")) {
        missing("Java JDK (javac + java)");
        return;
    }

    versionHint("javac", "-version");

    const fs::path source = dir / "DevCheckerJavaTest.java";
    const fs::path classFile = dir / "DevCheckerJavaTest.class";

    const std::string code =
        "public class DevCheckerJavaTest {\n"
        " public static void main(String[] args) {\n"
        "  System.out.println(\"Java works!\");\n"
        " }\n"
        "}\n";

    if (!writeFile(source, code)) {
        result("Java test-file creation", false);
        return;
    }

    if (runCommand(
        "javac -d " + quote(dir) + " " + quote(source)
    )) {
        result("Java compilation", true);

        result(
            "Java execution",
            runCommand(
                "java -cp " + quote(dir) +
                " DevCheckerJavaTest"
            )
        );
    }
    else {
        result("Java compilation", false);
    }

    std::error_code ec;
    fs::remove(classFile, ec);
}

// ==================================================
// KOTLIN
// ==================================================

void checkKotlin(const fs::path& dir) {
    heading("KOTLIN");

    if (!commandExists("kotlinc") || !commandExists("java")) {
        missing("Kotlin compiler / Java runtime");
        return;
    }

    versionHint("kotlinc", "-version");

    const fs::path source = dir / "kotlin_test.kt";
    const fs::path jar = dir / "kotlin_test.jar";

    if (!writeFile(
        source,
        "fun main() { println(\"Kotlin works!\") }\n"
    )) {
        result("Kotlin test-file creation", false);
        return;
    }

    compileAndRun(
        "Kotlin",
        "kotlinc " + quote(source) +
        " -include-runtime -d " + quote(jar),
        "java -jar " + quote(jar),
        jar
    );
}

// ==================================================
// C# / .NET
// ==================================================

void checkCSharp(const fs::path& dir) {
    heading("C# / .NET");

    if (!commandExists("dotnet")) {
        missing(".NET SDK (dotnet)");
        return;
    }

    versionHint("dotnet", "--version");

    const fs::path project = dir / "CSharpTest";

    std::error_code ec;
    fs::create_directories(project, ec);

    if (ec) {
        result("C# temporary project creation", false);
        return;
    }

    const std::string projectFile =
        "<Project Sdk=\"Microsoft.NET.Sdk\">\n"
        " <PropertyGroup>\n"
        "  <OutputType>Exe</OutputType>\n"
        "  <TargetFramework>net8.0</TargetFramework>\n"
        " </PropertyGroup>\n"
        "</Project>\n";

    if (!writeFile(
        project / "CSharpTest.csproj",
        projectFile
    ) ||
    !writeFile(
        project / "Program.cs",
        "Console.WriteLine(\"C# works!\");\n"
    )) {
        result("C# test project creation", false);
        return;
    }

    const std::string build =
        "dotnet build " +
        quote(project / "CSharpTest.csproj") +
        " --nologo -o " +
        quote(project / "out");

    if (runCommand(build)) {
        result("C# compilation", true);

        result(
            "C# execution",
            runCommand(
                quote(project / "out" / "CSharpTest.exe")
            )
        );
    }
    else {
        result("C# compilation", false);

        std::cout
            << "  Note: This test targets .NET 8.0.\n";
    }
}

// ==================================================
// GO
// ==================================================

void checkGo(const fs::path& dir) {
    heading("GO");

    if (!commandExists("go")) {
        missing("Go");
        return;
    }

    versionHint("go", "version");

    const fs::path source = dir / "go_test.go";
    const fs::path exe = dir / "go_test.exe";

    if (!writeFile(
        source,
        "package main\n"
        "import \"fmt\"\n"
        "func main() { fmt.Println(\"Go works!\") }\n"
    )) {
        result("Go test-file creation", false);
        return;
    }

    compileAndRun(
        "Go",
        "go build -o " + quote(exe) +
        " " + quote(source),
        quote(exe),
        exe
    );
}

// ==================================================
// JAVASCRIPT
// ==================================================

void checkJavaScript(const fs::path& dir) {
    heading("JAVASCRIPT / NODE.JS");

    if (!commandExists("node")) {
        missing("Node.js");
        return;
    }

    versionHint("node", "--version");

    const fs::path source = dir / "javascript_test.js";

    if (!writeFile(
        source,
        "console.log('JavaScript works!');\n"
    )) {
        result("JavaScript test-file creation", false);
        return;
    }

    result(
        "JavaScript execution",
        runCommand("node " + quote(source))
    );
}

// ==================================================
// TYPESCRIPT
// ==================================================

void checkTypeScript(const fs::path& dir) {
    heading("TYPESCRIPT");

    if (!commandExists("tsc") || !commandExists("node")) {
        missing("TypeScript compiler (tsc) and/or Node.js");
        return;
    }

    versionHint("tsc", "--version");

    const fs::path source = dir / "typescript_test.ts";
    const fs::path output = dir / "typescript_test.js";

    if (!writeFile(
        source,
        "console.log('TypeScript works!');\n"
    )) {
        result("TypeScript test-file creation", false);
        return;
    }

    if (runCommand(
        "tsc --target ES2020 --module none "
        "--skipLibCheck --outDir " +
        quote(dir) + " " + quote(source)
    )) {
        result("TypeScript compilation", true);

        result(
            "TypeScript execution",
            runCommand("node " + quote(output))
        );
    }
    else {
        result("TypeScript compilation", false);
    }
}

// ==================================================
// PHP
// ==================================================

void checkPHP(const fs::path& dir) {
    heading("PHP");

    if (!commandExists("php")) {
        missing("PHP");
        return;
    }

    versionHint("php", "--version");

    const fs::path source = dir / "php_test.php";

    if (!writeFile(
        source,
        "<?php echo \"PHP works!\\n\"; ?>\n"
    )) {
        result("PHP test-file creation", false);
        return;
    }

    result(
        "PHP execution",
        runCommand("php " + quote(source))
    );
}

// ==================================================
// SWIFT
// ==================================================

void checkSwift(const fs::path& dir) {
    heading("SWIFT");

    if (!commandExists("swiftc")) {
        missing("Swift compiler (swiftc)");
        return;
    }

    versionHint("swiftc", "--version");

    const fs::path source = dir / "swift_test.swift";
    const fs::path exe = dir / "swift_test.exe";

    if (!writeFile(
        source,
        "print(\"Swift works!\")\n"
    )) {
        result("Swift test-file creation", false);
        return;
    }

    compileAndRun(
        "Swift",
        "swiftc " + quote(source) +
        " -o " + quote(exe),
        quote(exe),
        exe
    );
}

// ==================================================
// RUBY
// ==================================================

void checkRuby(const fs::path& dir) {
    heading("RUBY");

    if (!commandExists("ruby")) {
        missing("Ruby");
        return;
    }

    versionHint("ruby", "--version");

    const fs::path source = dir / "ruby_test.rb";

    if (!writeFile(
        source,
        "puts 'Ruby works!'\n"
    )) {
        result("Ruby test-file creation", false);
        return;
    }

    result(
        "Ruby execution",
        runCommand("ruby " + quote(source))
    );
}

// ==================================================
// PERL
// ==================================================

void checkPerl(const fs::path& dir) {
    heading("PERL");

    if (!commandExists("perl")) {
        missing("Perl");
        return;
    }

    versionHint("perl", "-v");

    const fs::path source = dir / "perl_test.pl";

    if (!writeFile(
        source,
        "print \"Perl works!\\n\";\n"
    )) {
        result("Perl test-file creation", false);
        return;
    }

    result(
        "Perl execution",
        runCommand("perl " + quote(source))
    );
}

// ==================================================
// LUA
// ==================================================

void checkLua(const fs::path& dir) {
    heading("LUA");

    std::string interpreter;

    if (commandExists("lua"))
        interpreter = "lua";
    else if (commandExists("luajit"))
        interpreter = "luajit";

    if (interpreter.empty()) {
        missing("Lua / LuaJIT");
        return;
    }

    versionHint(interpreter, "-v");

    const fs::path source = dir / "lua_test.lua";

    if (!writeFile(
        source,
        "print('Lua works!')\n"
    )) {
        result("Lua test-file creation", false);
        return;
    }

    result(
        "Lua execution",
        runCommand(interpreter + " " + quote(source))
    );
}

// ==================================================
// R
// ==================================================

void checkR(const fs::path& dir) {
    heading("R");

    if (!commandExists("Rscript")) {
        missing("Rscript");
        return;
    }

    versionHint("Rscript", "--version");

    const fs::path source = dir / "r_test.R";

    if (!writeFile(
        source,
        "cat('R works!\\n')\n"
    )) {
        result("R test-file creation", false);
        return;
    }

    result(
        "R execution",
        runCommand("Rscript " + quote(source))
    );
}

// ==================================================
// POWERSHELL
// ==================================================

void checkPowerShell(const fs::path& dir) {
    heading("POWERSHELL");

    std::string shell;

    if (commandExists("pwsh"))
        shell = "pwsh";
    else if (commandExists("powershell"))
        shell = "powershell";

    if (shell.empty()) {
        missing("PowerShell");
        return;
    }

    versionHint(
        shell,
        "-NoProfile -Command \"$PSVersionTable.PSVersion\""
    );

    const fs::path source = dir / "powershell_test.ps1";

    if (!writeFile(
        source,
        "Write-Output 'PowerShell works!'\n"
    )) {
        result("PowerShell test-file creation", false);
        return;
    }

    result(
        "PowerShell execution",
        runCommand(
            shell +
            " -NoProfile -ExecutionPolicy Bypass -File " +
            quote(source)
        )
    );
}

// ==================================================
// BASH
// ==================================================

void checkBash(const fs::path& dir) {
    heading("BASH");

    if (!commandExists("bash")) {
        missing("Bash");
        return;
    }

    versionHint("bash", "--version");

    const fs::path source = dir / "bash_test.sh";

    if (!writeFile(
        source,
        "echo 'Bash works!'\n"
    )) {
        result("Bash test-file creation", false);
        return;
    }

    result(
        "Bash execution",
        runCommand("bash " + quote(source))
    );
}

// ==================================================
// NASM
// ==================================================

void checkNasm(const fs::path& dir) {
    heading("ASSEMBLY / NASM");

    if (!commandExists("nasm")) {
        missing("NASM");
        return;
    }

    g_detectionOnly = true;

    result("NASM detection", true);

    versionHint("nasm", "-v");

    std::cout
        << "NASM detected. Full Assembly compile-and-run "
           "testing requires a linker and runtime setup.\n";
}

// ==================================================
// FORTRAN
// ==================================================

void checkFortran(const fs::path& dir) {
    heading("FORTRAN");

    if (!commandExists("gfortran")) {
        missing("GFortran");
        return;
    }

    versionHint("gfortran", "--version");

    const fs::path source = dir / "fortran_test.f90";
    const fs::path exe = dir / "fortran_test.exe";

    if (!writeFile(
        source,
        "program test\n"
        " print *, 'Fortran works!'\n"
        "end program test\n"
    )) {
        result("Fortran test-file creation", false);
        return;
    }

    compileAndRun(
        "Fortran",
        "gfortran " + quote(source) +
        " -o " + quote(exe),
        quote(exe),
        exe
    );
}

// ==================================================
// PASCAL
// ==================================================

void checkPascal(const fs::path& dir) {
    heading("PASCAL");

    if (!commandExists("fpc")) {
        missing("Free Pascal (FPC)");
        return;
    }

    versionHint("fpc", "-iV");

    const fs::path source = dir / "pascal_test.pas";
    const fs::path exe = dir / "pascal_test.exe";

    if (!writeFile(
        source,
        "program DevCheckerTest;\n"
        "begin\n"
        "  writeln('Pascal works!');\n"
        "end.\n"
    )) {
        result("Pascal test-file creation", false);
        return;
    }

    compileAndRun(
        "Pascal",
        "fpc -o" + quote(exe) + " " + quote(source),
        quote(exe),
        exe
    );
}

// ==================================================
// SQLITE
// ==================================================

void checkSqlite(const fs::path& dir) {
    heading("SQLITE");

    if (!commandExists("sqlite3")) {
        missing("SQLite command-line tool (sqlite3)");

        std::cout
            << "SQLite may still be available through an "
               "application or programming-language library.\n";

        return;
    }

    versionHint("sqlite3", "--version");

    const fs::path database = dir / "sqlite_test.db";
    const fs::path sql = dir / "sqlite_test.sql";

    const std::string script =
        ".bail on\n"
        "CREATE TABLE devchecker_test "
        "(id INTEGER PRIMARY KEY, name TEXT);\n"
        "INSERT INTO devchecker_test (name) "
        "VALUES ('DEV CHECKER');\n"
        "SELECT name FROM devchecker_test WHERE id = 1;\n";

    if (!writeFile(sql, script)) {
        result("SQLite test-script creation", false);
        return;
    }

    const std::string command =
        "sqlite3 " + quote(database) +
        " < " + quote(sql);

    result(
        "SQLite database / SQL query test",
        runCommand(command)
    );
}

// ==================================================
// SQL CLIENTS
// ==================================================

void checkSqlClient(
    const std::string& displayName,
    const std::string& executable,
    const std::string& versionArgument
) {
    std::cout << "\n" << displayName << ":\n";

    if (!commandExists(executable)) {
        missing(displayName + " client (" + executable + ")");
        return;
    }

    result(displayName + " client detection", true);

    versionHint(executable, versionArgument);

    std::cout
        << "  Connection/query test skipped: a database "
           "server and connection settings are required.\n";
}

void checkSqlDatabases(const fs::path& dir) {
    heading("SQL / DATABASE TOOLS");

    checkSqlite(dir);

    checkSqlClient("MySQL", "mysql", "--version");
    checkSqlClient("MariaDB", "mariadb", "--version");
    checkSqlClient("PostgreSQL", "psql", "--version");
    checkSqlClient("Microsoft SQL Server", "sqlcmd", "-?");
    checkSqlClient("Oracle Database", "sqlplus", "-v");
    checkSqlClient("DuckDB", "duckdb", "--version");
    checkSqlClient("Firebird", "isql", "-z");
    checkSqlClient("IBM Db2", "db2", "?");
}

// ==================================================
// SPECIFIC C TEST
// ==================================================

void checkCOnly(const fs::path& dir) {
    heading("C SPECIFIC TEST");

    bool found = false;

    if (commandExists("gcc")) {
        found = true;
        std::cout << "\nGCC detected.\n";
        versionHint("gcc", "--version");
        testCCompiler(dir, "gcc", "GCC_C");
    }

    if (commandExists("clang")) {
        found = true;
        std::cout << "\nClang detected.\n";
        versionHint("clang", "--version");
        testCCompiler(dir, "clang", "Clang_C");
    }

    if (commandExists("cl")) {
        found = true;
        std::cout << "\nMSVC detected.\n";
        versionHint("cl", "");
        testCCompiler(dir, "cl", "MSVC_C", true);
    }

    if (!found)
        missing("C compiler (GCC, Clang, or MSVC)");
}

// ==================================================
// SPECIFIC C++ TEST
// ==================================================

void checkCppOnly(const fs::path& dir) {
    heading("C++ SPECIFIC TEST");

    bool found = false;

    if (commandExists("g++")) {
        found = true;
        std::cout << "\nG++ detected.\n";
        versionHint("g++", "--version");
        testCppCompiler(dir, "g++", "GCC_CXX");
    }

    if (commandExists("clang++")) {
        found = true;
        std::cout << "\nClang++ detected.\n";
        versionHint("clang++", "--version");
        testCppCompiler(dir, "clang++", "Clang_CXX");
    }

    if (commandExists("cl")) {
        found = true;
        std::cout << "\nMSVC detected.\n";
        versionHint("cl", "");
        testCppCompiler(dir, "cl", "MSVC_CXX", true);
    }

    if (!found)
        missing("C++ compiler (G++, Clang++, or MSVC)");
}

// ==================================================
// SPECIFIC LANGUAGE / TOOL TEST
// ==================================================

void runSpecificTest(const std::string& userInput) {
    const std::string name =
        lowerCase(trimInput(userInput));

    resetReport();

    TestWorkspace workspace;

    if (!workspace.ready) {
        std::cout
            << "\nERROR: Could not create temporary test directory.\n";
        return;
    }

    std::cout << "\nRequested test: " << name << '\n';

    std::cout
        << "Temporary workspace: "
        << workspace.path.string() << '\n';

    if (name == "c" || name == "c-lang") {
        checkCOnly(workspace.path);
    }
    else if (
        name == "cpp" ||
        name == "c++" ||
        name == "cxx" ||
        name == "cplusplus"
    ) {
        checkCppOnly(workspace.path);
    }
    else if (
        name == "python" ||
        name == "py" ||
        name == "python3"
    ) {
        checkPython(workspace.path);
    }
    else if (name == "rust" || name == "rs") {
        checkRust(workspace.path);
    }
    else if (name == "java") {
        checkJava(workspace.path);
    }
    else if (name == "kotlin" || name == "kt") {
        checkKotlin(workspace.path);
    }
    else if (
        name == "csharp" ||
        name == "c#" ||
        name == "cs" ||
        name == "dotnet"
    ) {
        checkCSharp(workspace.path);
    }
    else if (name == "go" || name == "golang") {
        checkGo(workspace.path);
    }
    else if (
        name == "javascript" ||
        name == "js" ||
        name == "node" ||
        name == "nodejs"
    ) {
        checkJavaScript(workspace.path);
    }
    else if (name == "typescript" || name == "ts") {
        checkTypeScript(workspace.path);
    }
    else if (name == "php") {
        checkPHP(workspace.path);
    }
    else if (name == "swift") {
        checkSwift(workspace.path);
    }
    else if (name == "ruby" || name == "rb") {
        checkRuby(workspace.path);
    }
    else if (name == "perl" || name == "pl") {
        checkPerl(workspace.path);
    }
    else if (name == "lua" || name == "luajit") {
        checkLua(workspace.path);
    }
    else if (name == "r" || name == "rscript") {
        checkR(workspace.path);
    }
    else if (
        name == "powershell" ||
        name == "ps" ||
        name == "pwsh"
    ) {
        checkPowerShell(workspace.path);
    }
    else if (name == "bash" || name == "sh") {
        checkBash(workspace.path);
    }
    else if (
        name == "nasm" ||
        name == "assembly" ||
        name == "asm"
    ) {
        checkNasm(workspace.path);
    }
    else if (
        name == "fortran" ||
        name == "f90" ||
        name == "gfortran"
    ) {
        checkFortran(workspace.path);
    }
    else if (name == "pascal" || name == "fpc") {
        checkPascal(workspace.path);
    }
    else if (name == "sqlite" || name == "sqlite3") {
        checkSqlite(workspace.path);
    }
    else if (name == "mysql") {
        g_detectionOnly = true;
        heading("MYSQL");
        checkSqlClient("MySQL", "mysql", "--version");
    }
    else if (name == "mariadb") {
        g_detectionOnly = true;
        heading("MARIADB");
        checkSqlClient("MariaDB", "mariadb", "--version");
    }
    else if (
        name == "postgresql" ||
        name == "postgres" ||
        name == "psql"
    ) {
        g_detectionOnly = true;
        heading("POSTGRESQL");
        checkSqlClient("PostgreSQL", "psql", "--version");
    }
    else if (
        name == "sqlserver" ||
        name == "mssql" ||
        name == "sqlcmd"
    ) {
        g_detectionOnly = true;
        heading("MICROSOFT SQL SERVER");
        checkSqlClient(
            "Microsoft SQL Server",
            "sqlcmd",
            "-?"
        );
    }
    else if (name == "oracle" || name == "sqlplus") {
        g_detectionOnly = true;
        heading("ORACLE DATABASE");
        checkSqlClient("Oracle Database", "sqlplus", "-v");
    }
    else if (name == "duckdb") {
        g_detectionOnly = true;
        heading("DUCKDB");
        checkSqlClient("DuckDB", "duckdb", "--version");
    }
    else if (name == "firebird" || name == "isql") {
        g_detectionOnly = true;
        heading("FIREBIRD");
        checkSqlClient("Firebird", "isql", "-z");
    }
    else if (name == "db2" || name == "ibmdb2") {
        g_detectionOnly = true;
        heading("IBM DB2");
        checkSqlClient("IBM Db2", "db2", "?");
    }
    else {
        heading("UNKNOWN LANGUAGE / TOOL");

        std::cout
            << "Unsupported language or tool: "
            << name << '\n';

        std::cout
            << "Use option 2 to see supported checks.\n";

        return;
    }

    showFinalReport();

    std::cout
        << "\nTemporary test files will be removed automatically.\n";
}

// ==================================================
// RUN ALL TESTS
// ==================================================

void runAllTests() {
    resetReport();

    TestWorkspace workspace;

    if (!workspace.ready) {
        std::cout
            << "\nERROR: Could not create a temporary test directory.\n";

        std::cout
            << "Check TEMP/TMP environment variables and permissions.\n";

        return;
    }

    std::cout
        << "\nTemporary workspace created:\n"
        << workspace.path.string() << "\n";

    checkCppAndC(workspace.path);
    checkPython(workspace.path);
    checkRust(workspace.path);
    checkJava(workspace.path);
    checkKotlin(workspace.path);
    checkCSharp(workspace.path);
    checkGo(workspace.path);
    checkJavaScript(workspace.path);
    checkTypeScript(workspace.path);
    checkPHP(workspace.path);
    checkSwift(workspace.path);
    checkRuby(workspace.path);
    checkPerl(workspace.path);
    checkLua(workspace.path);
    checkR(workspace.path);
    checkPowerShell(workspace.path);
    checkBash(workspace.path);
    checkNasm(workspace.path);
    checkFortran(workspace.path);
    checkPascal(workspace.path);
    checkSqlDatabases(workspace.path);

    showFinalReport();

    std::cout << "\nAll checks finished.\n";

    std::cout
        << "Temporary test files will now be removed automatically.\n";
}

// ==================================================
// SUPPORTED CHECKS
// ==================================================

void showSupported() {
    heading("SUPPORTED CHECKS");

    std::cout
        << "C / C++: GCC, G++, Clang, Clang++, MSVC\n"

        << "Other compilers: Rust, Java, Kotlin, .NET/C#, Go, Swift,\n"
        << "                 TypeScript, NASM, GFortran, Free Pascal\n"

        << "Interpreters/runtimes: Python, Node.js, PHP, Ruby, Perl,\n"
        << "                       Lua/LuaJIT, R, PowerShell, Bash\n"

        << "SQL/database clients: SQLite, MySQL, MariaDB, PostgreSQL,\n"
        << "                      SQL Server, Oracle, DuckDB, Firebird, Db2\n";

    std::cout << "\nAliases supported in specific testing:\n";

    std::cout
        << "C++: cpp, c++, cxx, cplusplus\n"
        << "C: c\n"
        << "Python: python, py, python3\n"
        << "JavaScript: javascript, js, node, nodejs\n"
        << "C#: csharp, c#, cs, dotnet\n"
        << "Go: go, golang\n"
        << "Rust: rust, rs\n"
        << "Kotlin: kotlin, kt\n"
        << "TypeScript: typescript, ts\n"
        << "Ruby: ruby, rb\n"
        << "Perl: perl, pl\n"
        << "Lua: lua, luajit\n"
        << "PowerShell: powershell, ps, pwsh\n"
        << "Bash: bash, sh\n"
        << "Assembly: nasm, assembly, asm\n"
        << "Fortran: fortran, f90, gfortran\n"
        << "Pascal: pascal, fpc\n"
        << "SQLite: sqlite, sqlite3\n"
        << "PostgreSQL: postgresql, postgres, psql\n"
        << "SQL Server: sqlserver, mssql, sqlcmd\n"
        << "Oracle: oracle, sqlplus\n"
        << "Firebird: firebird, isql\n"
        << "Db2: db2, ibmdb2\n";
}

// ==================================================
// MENU
// ==================================================

void showMenu() {
    heading("DEV CHECKER 1.5.6");

    std::cout << "1. Run all environment tests\n";
    std::cout << "2. Show supported checks\n";
    std::cout << "3. About DEV CHECKER\n";
    std::cout << "4. Test a specific language or tool\n";
    std::cout << "0. Exit\n";

    std::cout << "\nSelect an option: ";
}

// ==================================================
// MAIN
// ==================================================

int main() {
    std::cout << "Welcome to DEV CHECKER!\n";
    std::cout << "Version 1.5.6 - Terminal Edition\n";
    std::cout << "Nebula Verse Studios\n";
    std::cout << "Windows | C++17\n";

    while (true) {
        showMenu();

        int choice = -1;

        if (!(std::cin >> choice)) {
            std::cout << "\nInvalid input. Goodbye!\n";
            break;
        }

        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(),
            '\n'
        );

        switch (choice) {

        case 1:
            runAllTests();
            break;

        case 2:
            showSupported();
            break;

        case 3:
            heading("ABOUT");

            std::cout
                << "DEV CHECKER is a developer environment "
                   "diagnostic tool.\n";

            std::cout
                << "It detects development tools and runs "
                   "temporary test programs.\n";

            std::cout
                << "Version: 1.5.6\n";

            std::cout
                << "Terminal Edition | Windows | C++17\n";

            std::cout
                << "Developed by Nebula Verse Studios.\n";

            break;

        case 4: {
            std::string language;

            heading("SPECIFIC LANGUAGE / TOOL TEST");

            std::cout
                << "Enter language or tool name: ";

            std::getline(std::cin, language);

            if (trimInput(language).empty()) {
                std::cout
                    << "\nNo language or tool entered.\n";

                break;
            }

            runSpecificTest(language);

            break;
        }

        case 0:
            std::cout << "Goodbye!\n";
            return 0;

        default:
            std::cout
                << "Invalid option. Please try again.\n";

            break;
        }
    }

    return 0;
}