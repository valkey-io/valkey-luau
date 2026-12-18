#include "luau_compat.h"

#include <cstdlib>
#include <cstring>
#include <new>
#include <string>

#include "Luau/BytecodeBuilder.h"
#include "Luau/Compiler.h"
#include "Luau/Parser.h"
#include "lstate.h"

void luauDisableBuiltinPcall(lua_State *L) {
    L->global->builtinPcall = nullptr;
}

static std::string parseErrorMessage(const Luau::ParseError &error, Luau::Lexer &lexer) {
    std::string message = error.what();
    if (message.find('\\') == std::string::npos) return message;

    const Luau::Location &location = error.getLocation();
    do {
        if (lexer.next().type == Luau::Lexeme::Eof) return message;
    } while (lexer.current().location.begin < location.begin);

    Luau::Lexeme token = lexer.current();
    if (token.location != location) return message;

    lexer.setSkipComments(true);
    int depth = 0;
    while (depth || token.type == Luau::Lexeme::Attribute || token.type == Luau::Lexeme::AttributeOpen) {
        if (token.type == Luau::Lexeme::AttributeOpen || token.type == '[') ++depth;
        if (token.type == ']') --depth;
        token = lexer.next();
        if (token.type == Luau::Lexeme::Eof) return message;
    }
    if (token.type != Luau::Lexeme::QuotedString) return message;

    size_t pos = message.find(token.toString());
    if (pos == std::string::npos) return message;

    std::string value(token.data, token.getLength());
    if (!Luau::Lexer::fixupQuotedString(value) || value.find_first_of("\r\n") == std::string::npos ||
        value.find('\0') != std::string::npos)
        return message;
    message.replace(pos + 1, token.getLength(), value);
    return message;
}

static char *copyBytecode(const std::string &bytecode, size_t *bc_len) {
    *bc_len = bytecode.size();
    char *copy = static_cast<char *>(std::malloc(*bc_len));
    if (copy) std::memcpy(copy, bytecode.data(), *bc_len);
    return copy;
}

static char *compileError(const Luau::Location &location, std::string message, size_t *bc_len) {
    for (char &c : message) {
        if (c == '\r' || c == '\n') c = ' ';
    }
    return copyBytecode(Luau::BytecodeBuilder::getError(
        Luau::format(":%u: %s", location.begin.line + 1, message.c_str())), bc_len);
}

char *luauCompile(const char *code, size_t code_len, size_t *bc_len) try {
    Luau::Allocator allocator;
    Luau::AstNameTable names(allocator);
    Luau::ParseResult result = Luau::Parser::parse(code, code_len, names, allocator);
    if (!result.errors.empty()) {
        const Luau::ParseError &error = result.errors.front();
        Luau::Lexer lexer(code, code_len, names);
        return compileError(error.getLocation(), parseErrorMessage(error, lexer), bc_len);
    }

    try {
        Luau::BytecodeBuilder bytecode;
        Luau::compileOrThrow(bytecode, result, names);
        return copyBytecode(bytecode.getBytecode(), bc_len);
    } catch (const Luau::CompileError &error) {
        return compileError(error.getLocation(), error.what(), bc_len);
    }
} catch (const std::bad_alloc &) {
    return nullptr;
}
