// ----------------------------------------------------------
//
//
//
// Scanners are not extensible, so we have to copy them,
//
// To Update:
//  - delete everything under the comment block
//  - find and replace "tree_sitter_javascript" with "tree_sitter_glimmer_typescript"
//    - there should be 5 methods updated
//    - %s/tree_sitter_javascript/tree_sitter_glimmer_typescript/g
//
//
//
// ----------------------------------------------------------
#include "./tree-sitter-typescript/scanner.h"
#include <string.h>

enum GlimmerTokenType {
    RAW_TEXT = ERROR_RECOVERY + 1,
};

static bool scan_raw_text(void *payload, TSLexer *lexer) {
    lexer->mark_end(lexer);

    const char *end_delimiter = "</TEMPLATE";

    unsigned delimiter_index = 0;
    bool is_valid = false;
    while (lexer->lookahead) {
        if ((char)towupper(lexer->lookahead) == end_delimiter[delimiter_index]) {
            delimiter_index++;
            if (delimiter_index == strlen(end_delimiter)) {
                break;
            }
            advance(lexer);
        } else {
            is_valid = true;
            delimiter_index = 0;
            advance(lexer);
            lexer->mark_end(lexer);
        }
    }
    if (is_valid) {
        lexer->result_symbol = RAW_TEXT;
    }
    return is_valid;
}

/**
 * Accepts an automatic semicolon when a `<template>` opening tag lies ahead of the lexer.
 *
 * The lexer's lookahead must be the tag's `<`, and the token's end must already be marked where
 * the semicolon belongs. The tag is skipped over, never made part of the token, which therefore
 * stays zero-width.
 *
 * Returns true once the whole tag has been read. Returns false at the first character that
 * departs from it.
 */
static bool scan_automatic_semicolon_before_template(TSLexer *lexer) {
    const char *opening_tag = "<template>";
    for (unsigned i = 0; opening_tag[i] != '\0'; i++) {
        if (lexer->lookahead != opening_tag[i]) {
            return false;
        }
        skip(lexer);
    }
    lexer->result_symbol = AUTOMATIC_SEMICOLON;
    return true;
}

void *tree_sitter_glimmer_typescript_external_scanner_create() { return NULL; }

void tree_sitter_glimmer_typescript_external_scanner_destroy(void *payload) {}

unsigned tree_sitter_glimmer_typescript_external_scanner_serialize(void *payload, char *buffer) { return 0; }

void tree_sitter_glimmer_typescript_external_scanner_deserialize(void *payload, const char *buffer, unsigned length) {}

/**
 * Scans the next external token accepted by the parser, which can be the raw text of a
 * template's body or one of the TypeScript scanner's tokens.
 *
 * Automatic semicolons follow the TypeScript scanner's rules, with one addition: a semicolon
 * those rules refuse is still accepted when a `<template>` opening tag comes next, ending the
 * statement or class member that precedes the tag.
 */
bool tree_sitter_glimmer_typescript_external_scanner_scan(void *payload, TSLexer *lexer, const bool *valid_symbols) {
    if (valid_symbols[RAW_TEXT]) {
        return scan_raw_text(payload, lexer);
    }

    if (valid_symbols[AUTOMATIC_SEMICOLON] && !valid_symbols[TEMPLATE_CHARS]) {
        bool scanned_comment = false;
        if (scan_automatic_semicolon(lexer, valid_symbols, &scanned_comment)) {
            return true;
        }
        if (lexer->lookahead == '<') {
            return scan_automatic_semicolon_before_template(lexer);
        }
        if (!scanned_comment && valid_symbols[TERNARY_QMARK] && lexer->lookahead == '?') {
            return scan_ternary_qmark(lexer);
        }
        return false;
    }

    return external_scanner_scan(payload, lexer, valid_symbols);
}
