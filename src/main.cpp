// DEV CHECKER 1.5.5
// Windows edition - C++17
// Keeps the original compile/run testing approach and cleans its temporary files.

#include <cstdlib>
#include <cctype>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <system_error>

#ifdef _WIN32
#include <windows.h>
#endif

namespace fs = std::filesystem;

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
            std::chrono::high_resolution_clock::now().time_since_epoch().count();

        path = base / ("DevChecker_155_" + std::to_string(stamp));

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

std::string quote(const fs::path& p) {
    return "\"" + p.string() + "\"";
}

std::string lowerCase(std::string value) {
    for (char& ch : value)
        ch = static_cast<char>(
            std::tolower(static_cast<unsigned char>(ch)));
    return value;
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

// All command names passed to these helpers are fixed tool names,
// not text entered by the user.
bool commandExists(const std::string& command) {
    return std::system(("where " + command + " >nul 2>&1").c_str()) == 0;
}

bool runCommand(const std::string& command) {
    return std::system(command.c_str()) == 0;
}

void heading(const std::string& text) {
    std::cout << "\n==================================================\n";
    std::cout << " " << text << "\n";
    std::cout << "==================================================\n";
}

void result(const std::string& name, bool okay) {
    std::cout << (okay ? "[PASS] " : "[FAIL] ") << name << '\n';
}

void missing(const std::string& name) {
    std::cout << "[NOT FOUND] " << name << '\n';
}

void versionHint(const std::string& tool, const std::string& argument) {
    std::cout << "  Version information: ";
    if (!runCommand(tool + " " + argument))
        std::cout << "version command was unavailable or returned an error.\n";
}

bool compileAndRun(const std::string& label,
                   const std::string& compileCommand,
                   const std::string& runCommandLine,
                   const fs::path& expectedOutput) {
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

void testCppCompiler(const fs::path& dir,
                     const std::string& compiler,
                     const std::string& label,
                     bool msvc = false) {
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
        compile = compiler + " /nologo /EHsc " + quote(source) +
                  " /Fe:" + quote(exe) +
                  " /Fo:" + quote(obj) +
                  " /link /OUT:" + quote(exe);
    } else {
        compile = compiler + " " + quote(source) + " -o " + quote(exe);
    }

    compileAndRun(label, compile, quote(exe), exe);
}

void testCCompiler(const fs::path& dir,
                   const std::string& compiler,
                   const std::string& label,
                   bool msvc = false) {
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
        compile = compiler + " /nologo " + quote(source) +
                  " /Fe:" + quote(exe) +
                  " /Fo:" + quote(obj) +
                  " /link /OUT:" + quote(exe);
    } else {
        compile = compiler + " " + quote(source) + " -o " + quote(exe);
    }

    compileAndRun(label, compile, quote(exe), exe);
}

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
        std::cout << "\nMSVC detected (Developer Command Prompt environment).\n";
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

void checkPython(const fs::path& dir) {
    heading("PYTHON");
    std::string interpreter;

    if (commandExists("python")) interpreter = "python";
    else if (commandExists("py")) interpreter = "py";
    else if (commandExists("python3")) interpreter = "python3";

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
    result("Python execution", runCommand(interpreter + " " + quote(source)));
}

void checkRust(const fs::path& dir) {
    heading("RUST");
    if (!commandExists("rustc")) {
        missing("rustc");
        return;
    }

    versionHint("rustc", "--version");
    const fs::path source = dir / "rust_test.rs";
    const fs::path exe = dir / "rust_test.exe";
    if (!writeFile(source, "fn main() { println!(\"Rust works!\"); }\n")) {
        result("Rust test-file creation", false);
        return;
    }

    compileAndRun("Rust", "rustc " + quote(source) + " -o " + quote(exe),
                  quote(exe), exe);
}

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

    if (runCommand("javac -d " + quote(dir) + " " + quote(source))) {
        result("Java compilation", true);
        result("Java execution",
               runCommand("java -cp " + quote(dir) + " DevCheckerJavaTest"));
    } else {
        result("Java compilation", false);
    }
    std::error_code ec;
    fs::remove(classFile, ec);
}

void checkKotlin(const fs::path& dir) {
    heading("KOTLIN");
    if (!commandExists("kotlinc") || !commandExists("java")) {
        missing("Kotlin compiler / Java runtime");
        return;
    }

    versionHint("kotlinc", "-version");
    const fs::path source = dir / "kotlin_test.kt";
    const fs::path jar = dir / "kotlin_test.jar";

    if (!writeFile(source, "fun main() { println(\"Kotlin works!\") }\n")) {
        result("Kotlin test-file creation", false);
        return;
    }

    compileAndRun("Kotlin",
        "kotlinc " + quote(source) + " -include-runtime -d " + quote(jar),
        "java -jar " + quote(jar), jar);
}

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

    if (!writeFile(project / "CSharpTest.csproj", projectFile) ||
        !writeFile(project / "Program.cs",
                   "Console.WriteLine(\"C# works!\");\n")) {
        result("C# test project creation", false);
        return;
    }

    // Build and execute separately so the report distinguishes the two.
    const std::string build =
        "dotnet build " + quote(project / "CSharpTest.csproj") +
        " --nologo -o " + quote(project / "out");
    if (runCommand(build)) {
        result("C# compilation", true);
        result("C# execution",
               runCommand(quote(project / "out" / "CSharpTest.exe")));
    } else {
        result("C# compilation", false);
        std::cout << "  Note: this test targets .NET 8.0. Install the .NET 8 SDK "
                     "or adjust the target framework if needed.\n";
    }
}

void checkGo(const fs::path& dir) {
    heading("GO");
    if (!commandExists("go")) {
        missing("Go");
        return;
    }

    versionHint("go", "version");
    const fs::path source = dir / "go_test.go";
    const fs::path exe = dir / "go_test.exe";

    if (!writeFile(source,
        "package main\n"
        "import \"fmt\"\n"
        "func main() { fmt.Println(\"Go works!\") }\n")) {
        result("Go test-file creation", false);
        return;
    }

    compileAndRun("Go",
        "go build -o " + quote(exe) + " " + quote(source),
        quote(exe), exe);
}

void checkJavaScript(const fs::path& dir) {
    heading("JAVASCRIPT / NODE.JS");
    if (!commandExists("node")) {
        missing("Node.js");
        return;
    }

    versionHint("node", "--version");
    const fs::path source = dir / "javascript_test.js";
    if (!writeFile(source, "console.log('JavaScript works!');\n")) {
        result("JavaScript test-file creation", false);
        return;
    }
    result("JavaScript execution", runCommand("node " + quote(source)));
}

void checkTypeScript(const fs::path& dir) {
    heading("TYPESCRIPT");
    if (!commandExists("tsc") || !commandExists("node")) {
        missing("TypeScript compiler (tsc) and/or Node.js");
        return;
    }

    versionHint("tsc", "--version");
    const fs::path source = dir / "typescript_test.ts";
    const fs::path output = dir / "typescript_test.js";

    if (!writeFile(source, "console.log('TypeScript works!');\n")) {
        result("TypeScript test-file creation", false);
        return;
    }

    if (runCommand("tsc --target ES2020 --module none --skipLibCheck --outDir " +
                   quote(dir) + " " + quote(source))) {
        result("TypeScript compilation", true);
        result("TypeScript execution", runCommand("node " + quote(output)));
    } else {
        result("TypeScript compilation", false);
    }
}

void checkPHP(const fs::path& dir) {
    heading("PHP");
    if (!commandExists("php")) {
        missing("PHP");
        return;
    }

    versionHint("php", "--version");
    const fs::path source = dir / "php_test.php";
    if (!writeFile(source, "<?php echo \"PHP works!\\n\"; ?>\n")) {
        result("PHP test-file creation", false);
        return;
    }
    result("PHP execution", runCommand("php " + quote(source)));
}

void checkSwift(const fs::path& dir) {
    heading("SWIFT");
    if (!commandExists("swiftc")) {
        missing("Swift compiler (swiftc)");
        return;
    }

    versionHint("swiftc", "--version");
    const fs::path source = dir / "swift_test.swift";
    const fs::path exe = dir / "swift_test.exe";

    if (!writeFile(source, "print(\"Swift works!\")\n")) {
        result("Swift test-file creation", false);
        return;
    }

    compileAndRun("Swift",
        "swiftc " + quote(source) + " -o " + quote(exe),
        quote(exe), exe);
}

void checkRuby(const fs::path& dir) {
    heading("RUBY");
    if (!commandExists("ruby")) {
        missing("Ruby");
        return;
    }

    versionHint("ruby", "--version");
    const fs::path source = dir / "ruby_test.rb";
    if (!writeFile(source, "puts 'Ruby works!'\n")) {
        result("Ruby test-file creation", false);
        return;
    }
    result("Ruby execution", runCommand("ruby " + quote(source)));
}

void checkPerl(const fs::path& dir) {
    heading("PERL");
    if (!commandExists("perl")) {
        missing("Perl");
        return;
    }

    versionHint("perl", "-v");
    const fs::path source = dir / "perl_test.pl";
    if (!writeFile(source, "print \"Perl works!\\n\";\n")) {
        result("Perl test-file creation", false);
        return;
    }
    result("Perl execution", runCommand("perl " + quote(source)));
}

void checkLua(const fs::path& dir) {
    heading("LUA");
    std::string interpreter;
    if (commandExists("lua")) interpreter = "lua";
    else if (commandExists("luajit")) interpreter = "luajit";

    if (interpreter.empty()) {
        missing("Lua / LuaJIT");
        return;
    }

    versionHint(interpreter, "-v");
    const fs::path source = dir / "lua_test.lua";
    if (!writeFile(source, "print('Lua works!')\n")) {
        result("Lua test-file creation", false);
        return;
    }
    result("Lua execution", runCommand(interpreter + " " + quote(source)));
}

void checkR(const fs::path& dir) {
    heading("R");
    if (!commandExists("Rscript")) {
        missing("Rscript");
        return;
    }

    versionHint("Rscript", "--version");
    const fs::path source = dir / "r_test.R";
    if (!writeFile(source, "cat('R works!\\n')\n")) {
        result("R test-file creation", false);
        return;
    }
    result("R execution", runCommand("Rscript " + quote(source)));
}

void checkPowerShell(const fs::path& dir) {
    heading("POWERSHELL");
    std::string shell;
    if (commandExists("pwsh")) shell = "pwsh";
    else if (commandExists("powershell")) shell = "powershell";

    if (shell.empty()) {
        missing("PowerShell");
        return;
    }

    versionHint(shell, "-NoProfile -Command \"$PSVersionTable.PSVersion\"");
    const fs::path source = dir / "powershell_test.ps1";
    if (!writeFile(source, "Write-Output 'PowerShell works!'\n")) {
        result("PowerShell test-file creation", false);
        return;
    }
    result("PowerShell execution",
           runCommand(shell + " -NoProfile -ExecutionPolicy Bypass -File " +
                      quote(source)));
}

void checkBash(const fs::path& dir) {
    heading("BASH");
    if (!commandExists("bash")) {
        missing("Bash");
        return;
    }

    versionHint("bash", "--version");
    const fs::path source = dir / "bash_test.sh";
    if (!writeFile(source, "echo 'Bash works!'\n")) {
        result("Bash test-file creation", false);
        return;
    }
    result("Bash execution", runCommand("bash " + quote(source)));
}

void checkNasm(const fs::path& dir) {
    heading("ASSEMBLY / NASM");
    if (!commandExists("nasm")) {
        missing("NASM");
        return;
    }

    versionHint("nasm", "-v");
    std::cout << "NASM was detected. A full Assembly compile-and-run test "
                 "requires a platform-specific linker and runtime setup.\n";
}

void checkFortran(const fs::path& dir) {
    heading("FORTRAN");
    if (!commandExists("gfortran")) {
        missing("GFortran");
        return;
    }

    versionHint("gfortran", "--version");
    const fs::path source = dir / "fortran_test.f90";
    const fs::path exe = dir / "fortran_test.exe";

    if (!writeFile(source,
        "program test\n"
        " print *, 'Fortran works!'\n"
        "end program test\n")) {
        result("Fortran test-file creation", false);
        return;
    }

    compileAndRun("Fortran",
        "gfortran " + quote(source) + " -o " + quote(exe),
        quote(exe), exe);
}

void checkPascal(const fs::path& dir) {
    heading("PASCAL");
    if (!commandExists("fpc")) {
        missing("Free Pascal (FPC)");
        return;
    }

    versionHint("fpc", "-iV");
    const fs::path source = dir / "pascal_test.pas";
    const fs::path exe = dir / "pascal_test.exe";

    if (!writeFile(source,
        "program DevCheckerTest;\n"
        "begin\n"
        "  writeln('Pascal works!');\n"
        "end.\n")) {
        result("Pascal test-file creation", false);
        return;
    }

    compileAndRun("Pascal",
        "fpc -o" + quote(exe) + " " + quote(source),
        quote(exe), exe);
}

void checkSqlite(const fs::path& dir) {
    heading("SQLITE");
    if (!commandExists("sqlite3")) {
        missing("SQLite command-line tool (sqlite3)");
        std::cout << "  SQLite may still be available through an application "
                     "or programming-language library.\n";
        return;
    }

    versionHint("sqlite3", "--version");

    const fs::path database = dir / "sqlite_test.db";
    const fs::path sql = dir / "sqlite_test.sql";

    const std::string script =
        ".bail on\n"
        "CREATE TABLE devchecker_test (id INTEGER PRIMARY KEY, name TEXT);\n"
        "INSERT INTO devchecker_test (name) VALUES ('DEV CHECKER');\n"
        "SELECT name FROM devchecker_test WHERE id = 1;\n";

    if (!writeFile(sql, script)) {
        result("SQLite test-script creation", false);
        return;
    }

    // sqlite3 reads SQL from stdin. The temporary database is isolated.
    const std::string command =
        "sqlite3 " + quote(database) + " < " + quote(sql);
    result("SQLite database / SQL query test", runCommand(command));
}

void checkSqlClient(const std::string& displayName,
                    const std::string& executable,
                    const std::string& versionArgument) {
    std::cout << "\n" << displayName << ":\n";
    if (!commandExists(executable)) {
        missing(displayName + " client (" + executable + ")");
        return;
    }

    result(displayName + " client detection", true);
    versionHint(executable, versionArgument);
    std::cout << "  Connection/query test skipped: a database server and "
                 "connection settings are required.\n";
}

void checkSqlDatabases(const fs::path& dir) {
    heading("SQL / DATABASE TOOLS");

    // SQLite is embedded/local and can be tested without a database server.
    checkSqlite(dir);

    // These checks detect command-line clients only. They do not assume
    // that a server is installed, running, or configured.
    checkSqlClient("MySQL", "mysql", "--version");
    checkSqlClient("MariaDB", "mariadb", "--version");
    checkSqlClient("PostgreSQL", "psql", "--version");
    checkSqlClient("Microsoft SQL Server", "sqlcmd", "-?");
    checkSqlClient("Oracle Database", "sqlplus", "-v");
    checkSqlClient("DuckDB", "duckdb", "--version");
    checkSqlClient("Firebird", "isql", "-z");
    checkSqlClient("IBM Db2", "db2", "?");
}

void runAllTests() {
    TestWorkspace workspace;
    if (!workspace.ready) {
        std::cout << "\nERROR: Could not create a temporary test directory.\n";
        std::cout << "Check the TEMP/TMP environment variables and permissions.\n";
        return;
    }

    std::cout << "\nTemporary workspace created:\n"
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

    std::cout << "\nAll checks finished.\n";
    std::cout << "Temporary test files will now be removed automatically.\n";
}

void showMenu() {
    heading("DEV CHECKER 1.5.5");
    std::cout << "1. Run all environment tests\n";
    std::cout << "2. Show supported checks\n";
    std::cout << "3. About DEV CHECKER\n";
    std::cout << "0. Exit\n";
    std::cout << "\nSelect an option: ";
}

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
}

int main() {
    std::cout << "Welcome to DEV CHECKER!\n";
    std::cout << "Version 1.5.5 - Terminal Edition\n";
    std::cout << "Windows | C++17\n";

    while (true) {
        showMenu();

        int choice = -1;
        if (!(std::cin >> choice)) {
            std::cout << "\nInvalid input. Goodbye!\n";
            break;
        }

        switch (choice) {
        case 1:
            runAllTests();
            break;
        case 2:
            showSupported();
            break;
        case 3:
            heading("ABOUT");
            std::cout << "DEV CHECKER is a developer environment diagnostic tool.\n";
            std::cout << "It detects tools and runs temporary test programs.\n";
            break;
        case 0:
            std::cout << "Goodbye!\n";
            return 0;
        default:
            std::cout << "Invalid option. Please try again.\n";
            break;
        }
    }

    return 0;
}
