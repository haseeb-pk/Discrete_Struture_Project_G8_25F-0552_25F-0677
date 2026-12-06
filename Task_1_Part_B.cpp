// Rules of Inference Tester
// An argument is VALID if, in every truth-table row where ALL premises
// are true (a "critical row"), the conclusion is also true.
//
// Internal one-character symbols:
//   ~ NOT   & AND   | OR   > IMPLIES (->)   = BICONDITIONAL (<->)


#include <iostream>
#include <string>
using namespace std;


const int MAX_PREMISES  = 5;
const int MAX_VARIABLES = 4;




//Character helpers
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




//Input cleaning
// Remove spaces, turn "<->" into '=' and "->" into '>'.
string convert_symbols(string raw_input) {
   string cleaned = "";
   int pos = 0;
   while (pos < raw_input.length()) {
       if (raw_input[pos] == ' ')                  { pos++; }
       else if (raw_input.substr(pos, 3) == "<->") { cleaned += '='; pos += 3; }
       else if (raw_input.substr(pos, 2) == "->")  { cleaned += '>'; pos += 2; }
       else                                        { cleaned += raw_input[pos]; pos++; }
   }
   return cleaned;
}




// Validation of ONE formula
// Prints "Rejected (label): reason" and returns false.
// label says which formula is bad ("Premise 2", "Conclusion").
bool reject(string label, string reason) {
   cout << "Rejected (" << label << "): " << reason << endl;
   return false;
}


// Returns true if the formula is well formed, otherwise prints the reason.
bool validate_formula(string formula, string label) {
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
           if (word.length() > 1)
               return reject(label, "variable \"" + word + "\" is longer than 1 character.");
           if (!is_operand(word[0]))
               return reject(label, "unknown symbol \"" + word + "\".");
       }
       else if (is_binary_operator(current) || current == '~' || current == '(' || current == ')') {
           pos++;
       }
       else {
           return reject(label, "unknown symbol \"" + string(1, current) + "\".");
       }
   }


   // Check 2: structure (brackets, operators in a row, missing operands)
   int open_brackets = 0;
   bool expecting_operand = true;   // true: next must be a variable, T, F, '(' or '~'
   for (int index = 0; index < formula.length(); index++) {
       char current = formula[index];
       if (current == '(') {
           if (!expecting_operand) return reject(label, "missing operator before '('.");
           open_brackets++;
       }
       else if (current == '~') {
           if (!expecting_operand) return reject(label, "'~' must come before an operand.");
       }
       else if (is_operand(current)) {
           if (!expecting_operand) return reject(label, "missing operator between two operands.");
           expecting_operand = false;
       }
       else if (is_binary_operator(current)) {
           if (expecting_operand) return reject(label, "operator with a missing operand.");
           expecting_operand = true;
       }
       else { // ')'
           if (expecting_operand) return reject(label, "missing operand before ')'.");
           open_brackets--;
           if (open_brackets < 0) return reject(label, "unbalanced parentheses.");
       }
   }
   if (open_brackets != 0) return reject(label, "unbalanced parentheses.");
   if (expecting_operand)  return reject(label, "formula is incomplete (missing operand).");


   return true;
}


// Add every NEW variable letter of this formula to "variables".
void collect_variables(string formula, string &variables) {
   for (int pos = 0; pos < formula.length(); pos++)
       if (is_variable(formula[pos]) && !contains_char(variables, formula[pos]))
           variables += formula[pos];
}




// Full bracketing (precedence ~ , & , | , -> , <->)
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
   if (top_level == new_level && new_op != '>') return true;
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




//  Truth-table evaluation
// True value of variable "var_index" in truth-table row "row" (row 0 = all True).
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




//Display: show '>' as -> and '=' as <->
string to_display(string formula) {
   string out = "";
   for (int pos = 0; pos < formula.length(); pos++) {
       if      (formula[pos] == '>') out += "->";
       else if (formula[pos] == '=') out += "<->";
       else                          out += formula[pos];
   }
   return out;
}




// Argument checking
// True if EVERY premise is true in this row (a "critical" row).
bool are_premises_true(string bracketed[], int premise_count, string variables, int row) {
   for (int index = 0; index < premise_count; index++)
       if (!evaluate_formula(bracketed[index], variables, row))
           return false;
   return true;
}


void print_header(string variables, string display_text[], int total) {
   for (int v = 0; v < variables.length(); v++)
       cout << variables[v] << "  ";
   for (int index = 0; index < total; index++)
       cout << display_text[index] << "  ";
   cout << endl;
}


// One table row. No end of line, so the caller can add a marker after it.
void print_row(int row, string variables, string bracketed[], string display_text[], int total) {
   int var_count = variables.length();
   for (int v = 0; v < var_count; v++)
       cout << (get_variable_value(row, v, var_count) ? 'T' : 'F') << "  ";
   for (int index = 0; index < total; index++) {
       cout << (evaluate_formula(bracketed[index], variables, row) ? 'T' : 'F');
       for (int space = 0; space <= display_text[index].length(); space++)
           cout << " "; 
   }
}


int main() {
   int premise_count;
   cout << "Enter number of premises (1 to " << MAX_PREMISES << "): ";
   cin >> premise_count;
   if (cin.fail() || premise_count < 1 || premise_count > MAX_PREMISES) {
       cout << "Rejected: number of premises must be between 1 and " << MAX_PREMISES << "." << endl;
       return 0;
   }
   cin.ignore(1000, '\n');  


   int total = premise_count + 1;        
   string display_text[MAX_PREMISES + 1]; 
   string bracketed[MAX_PREMISES + 1];   
   string variables = "";


   //  read the premises, then the conclusion
   for (int index = 0; index < total; index++) {
       string label;
       if (index < premise_count) label = "Premise " + string(1, char('1' + index));
       else                       label = "Conclusion";


       cout << label << ": ";
       string raw_input;
       getline(cin, raw_input);


       string cleaned = convert_symbols(raw_input);
       if (!validate_formula(cleaned, label)) return 0;   // reason already printed


       display_text[index] = to_display(cleaned);
       bracketed[index]    = add_brackets(cleaned);
       collect_variables(cleaned, variables);
   }


   // The 4-variable limit applies to the whole argument.
   if (variables.length() > MAX_VARIABLES) {
       cout << "Rejected: more than " << MAX_VARIABLES << " distinct variables." << endl;
       return 0;
   }


   int row_count = 1 << variables.length();   // 2 to the power (number of variables)


   //  pass 1: look for a counterexample
   // (a row where all premises are true but the conclusion is false)
   int counterexample_row = -1;
   for (int row = 0; row < row_count; row++) {
       if (are_premises_true(bracketed, premise_count, variables, row)
           && !evaluate_formula(bracketed[premise_count], variables, row)) {
           counterexample_row = row;
           break;
       }
   }


   //  pass 2: print the result
   cout << endl;
   if (counterexample_row == -1) {
       cout << "Valid" << endl;
       print_header(variables, display_text, total);
       for (int row = 0; row < row_count; row++) {
           print_row(row, variables, bracketed, display_text, total);
           if (are_premises_true(bracketed, premise_count, variables, row))
               cout << "<-- critical";
           cout << endl;
       }
   } else {
       cout << "False" << endl;
       cout << "Counterexample (all premises true, conclusion false):" << endl;
       print_header(variables, display_text, total);
       print_row(counterexample_row, variables, bracketed, display_text, total);
       cout << "<-- counterexample" << endl;
   }


   return 0;
}
