// Internal one-character symbols:
//   ~ NOT   & AND   | OR   > IMPLIES (->)   = BICONDITIONAL (<->)
// The formula is kept as a fully bracketed string: p&q|r -> ((p&q)|r)


#include <iostream>
#include <string>
using namespace std;


const int MAX_STEPS = 100;


// ---------- Character helpers ----------
bool is_variable(char ch)        { return ch >= 'a' && ch <= 'z'; }
bool is_constant(char ch)        { return ch == 'T' || ch == 'F'; }
bool is_operand(char ch)         { return is_variable(ch) || is_constant(ch); }
bool is_binary_operator(char ch) { return ch == '&' || ch == '|' || ch == '>' || ch == '='; }
bool is_word_char(char ch)       { return is_variable(ch) || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9'); }


bool contains_char(string text, char target) {
   for (int pos = 0; pos < text.length(); pos++)
       if (text[pos] == target) return true;
   return false;
}


/*It cuts out one piece of the formula, from position start to position end, and puts new text in its place. Every law uses it. A law finds a pattern, such as (p&p), and then calls replace_part to swap it for the simplified result, such as p */


void replace_part(string &formula, int start, int end, string text) {
   formula.replace(start, end - start + 1, text);
}


// ---------- Input cleaning ----------
// Remove spaces, turn "<->" into '=' and "->" into '>'.
string convert_symbols(string raw_input) {
   string cleaned = "";
   int pos = 0;
   while (pos < raw_input.length()) {
       if (raw_input[pos] == ' ')                         { pos++; }
       else if (raw_input.substr(pos, 3) == "<->")        { cleaned += '='; pos += 3; }
       else if (raw_input.substr(pos, 2) == "->")         { cleaned += '>'; pos += 2; }
       else                                               { cleaned += raw_input[pos]; pos++; }
   }
   return cleaned;
}


// ---------- Validation ----------
// Prints the reason and returns false if the input is bad.
// If it is good, "variables" gets the distinct variable letters.
bool validate_input(string formula, string &variables) {
   // Check 1: single-character variables, no unknown symbols
   int pos = 0;
   while (pos < formula.length()) {
       char current = formula[pos];
       if (is_word_char(current)) {
           string word = "";
           while (pos < formula.length() && is_word_char(formula[pos])) {
               word += formula[pos];
               pos++;
           }
           if (word.length() > 1) {
               cout << "Rejected: variable \"" << word << "\" is longer than 1 character." << endl;
               return false;
           }
           if (!is_operand(word[0])) {
               cout << "Rejected: unknown symbol \"" << word << "\"." << endl;
               return false;
           }
       }
       else if (is_binary_operator(current) || current == '~' || current == '(' || current == ')') {
           pos++;
       }
       else {
           cout << "Rejected: unknown symbol \"" << current << "\"." << endl;
           return false;
       }
   }


   // Check 2: structure (brackets, operators in a row, missing operands)
   int open_brackets = 0;
   bool expecting_operand = true;
   for (int index = 0; index < formula.length(); index++) {
       char current = formula[index];
       if (current == '(') {
           if (!expecting_operand) { cout << "Rejected: missing operator before '('." << endl; return false; }
           open_brackets++;
       }
       else if (current == '~') {
           if (!expecting_operand) { cout << "Rejected: '~' must come before an operand." << endl; return false; }
       }
       else if (is_operand(current)) {
           if (!expecting_operand) { cout << "Rejected: missing operator between two operands." << endl; return false; }
           expecting_operand = false;
       }
       else if (is_binary_operator(current)) {
           if (expecting_operand) { cout << "Rejected: operator with a missing operand." << endl; return false; }
           expecting_operand = true;
       }
       else { // ')'
           if (expecting_operand) { cout << "Rejected: missing operand before ')'." << endl; return false; }
           open_brackets--;
           if (open_brackets < 0) { cout << "Rejected: unbalanced parentheses." << endl; return false; }
       }
   }
   if (open_brackets != 0)  { cout << "Rejected: unbalanced parentheses." << endl; return false; }
   if (expecting_operand)   { cout << "Rejected: equation ends with an operator (missing operand)." << endl; return false; }


   // Check 3: token count (parentheses not counted)
   int token_count = 0;
   for (int index = 0; index < formula.length(); index++)
       if (formula[index] != '(' && formula[index] != ')') token_count++;
   if (token_count < 10) { cout << "Rejected: equation has " << token_count << " tokens (minimum is 10)." << endl; return false; }
   if (token_count > 20) { cout << "Rejected: equation has " << token_count << " tokens (maximum is 20)." << endl; return false; }


   // Check 4: at most 4 distinct variables
   variables = "";
   for (int index = 0; index < formula.length(); index++)
       if (is_variable(formula[index]) && !contains_char(variables, formula[index]))
           variables += formula[index];
   if (variables.length() > 4) { cout << "Rejected: more than 4 distinct variables." << endl; return false; }


   return true;
}


// ---------- Full bracketing (precedence ~ , & , | , -> , <->) ----------
int precedence_of(char op) {
   if (op == '~') return 5;
   if (op == '&') return 4;
   if (op == '|') return 3;
   if (op == '>') return 2;
   return 1; // '='
}


// Should the top operator be applied before the new one is pushed?
bool must_apply_first(char top_op, char new_op) {
   int top_level = precedence_of(top_op);
   int new_level = precedence_of(new_op);
   if (top_level > new_level) return true;
   if (top_level == new_level && new_op != '>') return true; // '>' groups right to left
   return false;
}


// Pop the top operator and return it.
char pop_op(char operator_stack[], int &operator_count) {
   operator_count--;
   return operator_stack[operator_count];
}


// Apply the top operator to the top value(s) of value_stack.
void apply_top_operator(string value_stack[], int &value_count,
                       char   operator_stack[], int &operator_count) {
   char op = pop_op(operator_stack, operator_count);
   if (op == '~') {
       value_stack[value_count - 1] = "~" + value_stack[value_count - 1];
   } else {
       string right_part = value_stack[value_count - 1];
       string left_part  = value_stack[value_count - 2];
       value_count -= 2;
       value_stack[value_count] = "(" + left_part + op + right_part + ")";
       value_count++;
   }
}


string add_brackets(string formula) {
   string value_stack[100];    int value_count = 0;
   char   operator_stack[100]; int operator_count = 0;


   for (int pos = 0; pos < formula.length(); pos++) {
       char current = formula[pos];
       if (is_operand(current)) {
           value_stack[value_count++] = string(1, current);
       }
       else if (current == '(' || current == '~') {
           operator_stack[operator_count++] = current;
       }
       else if (current == ')') {
           while (operator_stack[operator_count - 1] != '(')
               apply_top_operator(value_stack, value_count, operator_stack, operator_count);
           operator_count--; // discard the '('
       }
       else { // binary operator
           while (operator_count > 0
                  && operator_stack[operator_count - 1] != '('
                  && must_apply_first(operator_stack[operator_count - 1], current))
               apply_top_operator(value_stack, value_count, operator_stack, operator_count);
           operator_stack[operator_count++] = current;
       }
   }
   while (operator_count > 0)
       apply_top_operator(value_stack, value_count, operator_stack, operator_count);
   return value_stack[0];
}


// ---------- Helpers to look inside a bracketed string ----------
int find_matching_bracket(string formula, int open_pos) {
   int depth = 0;
   for (int pos = open_pos; pos < formula.length(); pos++) {
       if (formula[pos] == '(') depth++;
       if (formula[pos] == ')') { depth--; if (depth == 0) return pos; }
   }
   return -1;
}


// "(left op right)" splits into left, op, right.
bool split_binary(string text, string &left_part, char &op, string &right_part) {
   if (text.length() < 5 || text[0] != '(') return false;
   int depth = 0;
   for (int pos = 0; pos < text.length(); pos++) {
       if      (text[pos] == '(') depth++;
       else if (text[pos] == ')') depth--;
       else if (depth == 1 && is_binary_operator(text[pos])) {
           left_part  = text.substr(1, pos - 1);
           op         = text[pos];
           right_part = text.substr(pos + 1, text.length() - pos - 2);
           return true;
       }
   }
   return false;
}


bool is_complement(string first, string second) {
   if (first.length()  >= 2 && first[0]  == '~' && first.substr(1)  == second) return true;
   if (second.length() >= 2 && second[0] == '~' && second.substr(1) == first)  return true;
   return false;
}


bool binary_at(string formula, int start_pos, int &end_pos,
              string &left_part, char &op, string &right_part) {
   if (formula[start_pos] != '(') return false;
   end_pos = find_matching_bracket(formula, start_pos);
   return split_binary(formula.substr(start_pos, end_pos - start_pos + 1),
                       left_part, op, right_part);
}


bool negation_at(string formula, int start_pos, int &end_pos, string &inner_part) {
   if (formula[start_pos] != '~') return false;
   end_pos = start_pos;
   while (formula[end_pos] == '~') end_pos++;
   if (formula[end_pos] == '(') end_pos = find_matching_bracket(formula, end_pos);
   inner_part = formula.substr(start_pos + 1, end_pos - start_pos);
   return true;
}


// ---------- THE 13 LAWS ----------
// Each law finds its pattern, applies it ONCE and returns true.
// If the pattern is not found anywhere, it returns false.


// Law 1 - Identity: X & T = X,  X | F = X
bool apply_identity_law(string &formula) {
   for (int s = 0; s < formula.length(); s++) {
       int e; string L, R; char op;
       if (binary_at(formula, s, e, L, op, R)) {
           if (op == '&' && R == "T") { replace_part(formula, s, e, L); return true; }
           if (op == '&' && L == "T") { replace_part(formula, s, e, R); return true; }
           if (op == '|' && R == "F") { replace_part(formula, s, e, L); return true; }
           if (op == '|' && L == "F") { replace_part(formula, s, e, R); return true; }
       }
   }
   return false;
}


// Law 2 - Domination: X | T = T,  X & F = F
bool apply_domination_law(string &formula) {
   for (int s = 0; s < formula.length(); s++) {
       int e; string L, R; char op;
       if (binary_at(formula, s, e, L, op, R)) {
           if (op == '|' && (L == "T" || R == "T")) { replace_part(formula, s, e, "T"); return true; }
           if (op == '&' && (L == "F" || R == "F")) { replace_part(formula, s, e, "F"); return true; }
       }
   }
   return false;
}


// Law 3 - Idempotent: X | X = X,  X & X = X
bool apply_idempotent_law(string &formula) {
   for (int s = 0; s < formula.length(); s++) {
       int e; string L, R; char op;
       if (binary_at(formula, s, e, L, op, R)
           && (op == '&' || op == '|') && L == R) {
           replace_part(formula, s, e, L);
           return true;
       }
   }
   return false;
}


// Law 4 - Double Negation: ~~X = X
bool apply_double_negation_law(string &formula) {
   for (int s = 0; s < formula.length(); s++) {
       int e; string inner;
       if (negation_at(formula, s, e, inner) && inner[0] == '~') {
           replace_part(formula, s, e, inner.substr(1));
           return true;
       }
   }
   return false;
}


// Law 5 - Negation (Complement): X | ~X = T, X & ~X = F  (also ~T = F, ~F = T)
bool apply_complement_law(string &formula) {
   for (int s = 0; s < formula.length(); s++) {
       int e; string inner, L, R; char op;
       if (negation_at(formula, s, e, inner)) {
           if (inner == "T") { replace_part(formula, s, e, "F"); return true; }
           if (inner == "F") { replace_part(formula, s, e, "T"); return true; }
       }
       if (binary_at(formula, s, e, L, op, R) && is_complement(L, R)) {
           if (op == '|') { replace_part(formula, s, e, "T"); return true; }
           if (op == '&') { replace_part(formula, s, e, "F"); return true; }
       }
   }
   return false;
}


// Law 6 - Commutative: swap two single letters that are out of alphabetical order
bool apply_commutative_law(string &formula) {
   for (int s = 0; s < formula.length(); s++) {
       int e; string L, R; char op;
       if (binary_at(formula, s, e, L, op, R)
           && (op == '&' || op == '|')
           && L.length() == 1 && R.length() == 1 && L[0] > R[0]) {
           replace_part(formula, s, e, "(" + R + op + L + ")");
           return true;
       }
   }
   return false;
}


// Law 7 - Associative: ((A op B) op C) = (A op (B op C))
bool apply_associative_law(string &formula) {
   for (int s = 0; s < formula.length(); s++) {
       int e; string L, R; char op;
       if (binary_at(formula, s, e, L, op, R) && (op == '&' || op == '|')) {
           string A, B; char inner_op;
           if (split_binary(L, A, inner_op, B) && inner_op == op) {
               replace_part(formula, s, e, "(" + A + op + "(" + B + op + R + "))");
               return true;
           }
       }
   }
   return false;
}


// Helper for the Distributive law
bool is_same_or_complement(string a, string b) {
   return a == b || is_complement(a, b);
}


// Law 8 - Distributive (applied only when it will simplify the formula)
bool apply_distributive_law(string &formula) {
   for (int s = 0; s < formula.length(); s++) {
       int e; string L, R; char op;
       if (binary_at(formula, s, e, L, op, R) && (op == '&' || op == '|')) {
           char opp = (op == '&') ? '|' : '&';
           string Y, Z; char inner_op;
           // X op (Y opp Z)
           if (split_binary(R, Y, inner_op, Z) && inner_op == opp
               && (is_same_or_complement(L, Y) || is_same_or_complement(L, Z))) {
               replace_part(formula, s, e,
                   "((" + L + op + Y + ")" + opp + "(" + L + op + Z + "))");
               return true;
           }
           // (Y opp Z) op X
           if (split_binary(L, Y, inner_op, Z) && inner_op == opp
               && (is_same_or_complement(R, Y) || is_same_or_complement(R, Z))) {
               replace_part(formula, s, e,
                   "((" + Y + op + R + ")" + opp + "(" + Z + op + R + "))");
               return true;
           }
       }
   }
   return false;
}


// Law 9 - De Morgan: ~(A & B) = (~A | ~B),  ~(A | B) = (~A & ~B)
bool apply_de_morgan_law(string &formula) {
   for (int s = 0; s < formula.length(); s++) {
       int e; string inner;
       if (negation_at(formula, s, e, inner)) {
           string A, B; char op;
           if (split_binary(inner, A, op, B) && (op == '&' || op == '|')) {
               char new_op = (op == '&') ? '|' : '&';
               replace_part(formula, s, e, "(~" + A + new_op + "~" + B + ")");
               return true;
           }
       }
   }
   return false;
}


// Law 10 - Absorption: X | (X & Y) = X, X & (X | Y) = X
bool apply_absorption_law(string &formula) {
   for (int s = 0; s < formula.length(); s++) {
       int e; string L, R; char op;
       if (binary_at(formula, s, e, L, op, R) && (op == '&' || op == '|')) {
           char opp = (op == '&') ? '|' : '&';
           string A, B; char inner_op;
           if (split_binary(R, A, inner_op, B) && inner_op == opp
               && (L == A || L == B)) { replace_part(formula, s, e, L); return true; }
           if (split_binary(L, A, inner_op, B) && inner_op == opp
               && (R == A || R == B)) { replace_part(formula, s, e, R); return true; }
       }
   }
   return false;
}


// Law 11 - Conditional: (A -> B) = (~A | B)
bool apply_conditional_law(string &formula) {
   for (int s = 0; s < formula.length(); s++) {
       int e; string L, R; char op;
       if (binary_at(formula, s, e, L, op, R) && op == '>') {
           replace_part(formula, s, e, "(~" + L + "|" + R + ")");
           return true;
       }
   }
   return false;
}


// Law 12 - Biconditional: (A <-> B) = ((A -> B) & (B -> A))
bool apply_biconditional_law(string &formula) {
   for (int s = 0; s < formula.length(); s++) {
       int e; string L, R; char op;
       if (binary_at(formula, s, e, L, op, R) && op == '=') {
           replace_part(formula, s, e,
               "((" + L + ">" + R + ")&(" + R + ">" + L + "))");
           return true;
       }
   }
   return false;
}


// Law 13 - Contrapositive: (~A -> ~B) = (B -> A)
bool apply_contrapositive_law(string &formula) {
   for (int s = 0; s < formula.length(); s++) {
       int e; string L, R; char op;
       if (binary_at(formula, s, e, L, op, R)
           && op == '>' && L[0] == '~' && R[0] == '~') {
           replace_part(formula, s, e, "(" + R.substr(1) + ">" + L.substr(1) + ")");
           return true;
       }
   }
   return false;
}


// Truth-table check 
// True value of variable "var_index" in truth-table row "row".
bool get_variable_value(int row, int var_index, int var_count) {
   return ((row >> (var_count - 1 - var_index)) & 1) == 0;
}


// Apply '~' to a constant
char apply_unary_not(char c) { return (c == 'T') ? 'F' : 'T'; }


// Compute (a op b) where a and b are already T/F.
char compute_binary(char a, char op, char b) {
   bool x = (a == 'T'), y = (b == 'T'), r;
   if      (op == '&') r = x && y;
   else if (op == '|') r = x || y;
   else if (op == '>') r = (!x) || y;
   else                r = (x == y); // '='
   return r ? 'T' : 'F';
}


// Evaluate a bracketed formula on one row of the truth table.
bool evaluate_formula(string formula, string variables, int row) {
   int var_count = variables.length();


   // Replace every variable by 'T' or 'F'.
   for (int pos = 0; pos < formula.length(); pos++) {
       for (int v = 0; v < var_count; v++) {
           if (formula[pos] == variables[v]) {
               formula[pos] = get_variable_value(row, v, var_count) ? 'T' : 'F';
               break;
           }
       }
   }


   // Shrink the string until one character is left.
   while (formula.length() > 1) {
       bool reduced = false;
       for (int pos = 0; pos < formula.length(); pos++) {
           // ~T -> F,  ~F -> T
           if (formula[pos] == '~' && is_constant(formula[pos + 1])) {
               formula[pos] = apply_unary_not(formula[pos + 1]);
               formula.erase(pos + 1, 1);
               reduced = true; break;
           }
           // (T&F), (F|T) ... : 5 chars become 1
           if (formula[pos] == '(' && pos + 4 < formula.length()
               && is_constant(formula[pos + 1]) && is_binary_operator(formula[pos + 2])
               && is_constant(formula[pos + 3]) && formula[pos + 4] == ')') {
               formula[pos] = compute_binary(formula[pos + 1], formula[pos + 2], formula[pos + 3]);
               formula.erase(pos + 1, 4);
               reduced = true; break;
           }
       }
       if (!reduced) break;
   }
   return formula[0] == 'T';
}


bool are_equivalent(string a, string b, string variables) {
   int row_count = 1 << variables.length();
   for (int row = 0; row < row_count; row++)
       if (evaluate_formula(a, variables, row) != evaluate_formula(b, variables, row))
           return false;
   return true;
}


//  Display: show '>' as -> and '=' as <-> 
string to_display(string formula) {
   string out = "";
   for (int pos = 0; pos < formula.length(); pos++) {
       if      (formula[pos] == '>') out += "->";
       else if (formula[pos] == '=') out += "<->";
       else                          out += formula[pos];
   }
   return out;
}


int main() {
   cout << "Enter equation: ";
   string user_input;
   getline(cin, user_input);


   string formula = convert_symbols(user_input);
   string variables;
   if (!validate_input(formula, variables)) return 0;


   formula = add_brackets(formula);
   string original_formula = formula;


   cout << "Original: " << user_input << endl;


   int step_count = 0;
   while (step_count < MAX_STEPS) {
       string law_name;
       if      (apply_biconditional_law(formula))   law_name = "Biconditional Law";
       else if (apply_contrapositive_law(formula))  law_name = "Contrapositive Law";
       else if (apply_conditional_law(formula))     law_name = "Conditional Law";
       else if (apply_double_negation_law(formula)) law_name = "Double Negation Law";
       else if (apply_complement_law(formula))      law_name = "Negation (Complement) Law";
       else if (apply_identity_law(formula))        law_name = "Identity Law";
       else if (apply_domination_law(formula))      law_name = "Domination Law";
       else if (apply_idempotent_law(formula))      law_name = "Idempotent Law";
       else if (apply_absorption_law(formula))      law_name = "Absorption Law";
       else if (apply_de_morgan_law(formula))       law_name = "De Morgan's Law";
       else if (apply_distributive_law(formula))    law_name = "Distributive Law";
       else if (apply_associative_law(formula))     law_name = "Associative Law";
       else if (apply_commutative_law(formula))     law_name = "Commutative Law";
       else break;


       step_count++;
       cout << "Step " << step_count << ": " << to_display(formula)
            << "   [" << law_name << "]" << endl;
   }


   cout << "Final: " << to_display(formula) << endl;
   cout << "Truth-table check: "
        << (are_equivalent(original_formula, formula, variables) ? "EQUIVALENT" : "NOT EQUIVALENT")
        << endl;
   return 0;
}
