
//  Program FLow:  text -> scan_input() -> check_constraints() -> parse_*() -> tree
//             -> simplify loop (laws in fixed priority) -> truth tables
//

#include <iostream>
#include <string>
using namespace std;

const int NODE_VARIABLE = 0, NODE_CONSTANT = 1, NODE_NOT = 2, NODE_AND = 3,
          NODE_OR = 4, NODE_IMPLIES = 5, NODE_IFF = 6;
const int MAX_NODES = 20000;   
const int MAX_STEPS = 100;    
const int LAW_COUNT = 13;      

struct Node {
    int node_type;       
    char symbol;        
    int left_child;     
    int right_child;    
};
Node node_pool[MAX_NODES];
int node_count = 0;            

string cleaned_equation;         
int parse_position = 0;         
char distinct_variables[4];      
int variable_count = 0;          
bool variable_values[4];     


// make_node: creates a new node in the pool and returns its index.
// Example: make_node(NODE_AND, 0, a, b) builds the node "a AND b".

int make_node(int node_type, char symbol, int left_child, int right_child) {
    node_pool[node_count].node_type = node_type;
    node_pool[node_count].symbol = symbol;
    node_pool[node_count].left_child = left_child;
    node_pool[node_count].right_child = right_child;
    return node_count++;
}

// trees_are_same: recursively checks if two trees are identical (same shape
// and same symbols). Base case: a missing child (-1) only equals a missing child.
bool trees_are_same(int first_tree, int second_tree) {
    if (first_tree < 0 || second_tree < 0) return first_tree == second_tree;
    if (node_pool[first_tree].node_type != node_pool[second_tree].node_type ||
        node_pool[first_tree].symbol != node_pool[second_tree].symbol)
        return false;
    return trees_are_same(node_pool[first_tree].left_child, node_pool[second_tree].left_child) &&
           trees_are_same(node_pool[first_tree].right_child, node_pool[second_tree].right_child);
}

bool is_letter(char checking_character) {
    return (checking_character >= 'a' && checking_character <= 'z') ||
           (checking_character >= 'A' && checking_character <= 'Z');
}
bool is_digit(char checking_character) {
    return checking_character >= '0' && checking_character <= '9';
}
bool is_binary_operator(char checking_character) {
    return checking_character == '&' || checking_character == '|' ||
           checking_character == '>' || checking_character == '=';
}
bool is_true_constant(int node_index) {
    return node_pool[node_index].node_type == NODE_CONSTANT && node_pool[node_index].symbol == 'T';
}
bool is_false_constant(int node_index) {
    return node_pool[node_index].node_type == NODE_CONSTANT && node_pool[node_index].symbol == 'F';
}

bool is_negation_of(int first_tree, int second_tree) {
    return (node_pool[second_tree].node_type == NODE_NOT &&
            trees_are_same(first_tree, node_pool[second_tree].left_child)) ||
           (node_pool[first_tree].node_type == NODE_NOT &&
            trees_are_same(node_pool[first_tree].left_child, second_tree));
}

bool is_literal(int node_index) {
    return node_pool[node_index].node_type <= NODE_CONSTANT ||
           (node_pool[node_index].node_type == NODE_NOT &&
            node_pool[node_pool[node_index].left_child].node_type == NODE_VARIABLE);
}

int literal_sort_key(int node_index) {
    if (node_pool[node_index].node_type == NODE_NOT)
        return node_pool[node_pool[node_index].left_child].symbol * 2 + 1;
    return node_pool[node_index].symbol * 2;
}

//  PART 1: READING AND VALIDATING THE INPUT


// read_operator_symbol: looks at position start_index of the raw text. If an
// operator starts there, it stores a one-character code in operator_symbol and
// returns how many characters it used. Returns 0 if no operator starts here.
// Codes used inside the program: ~ & | > =   ("->" becomes '>', "<->" becomes '=')
int read_operator_symbol(const string& raw_input, int start_index, char& operator_symbol) {
    if (raw_input.compare(start_index, 3, "<->") == 0) { operator_symbol = '='; return 3; }
    if (raw_input.compare(start_index, 2, "->") == 0)  { operator_symbol = '>'; return 2; }
    char checking_character = raw_input[start_index];
    if (checking_character == '~' || is_binary_operator(checking_character)) {
        operator_symbol = checking_character;
        return 1;
    }
    return 0;
}
// scan_input: turns the raw line into cleaned_equation (spaces removed, every
// operator reduced to one character). Rejects unknown symbols and
// multi-character variable names such as "pq" or "x1".
bool scan_input(const string& raw_input) {
    int index = 0;
    while (index < (int)raw_input.size()) {
        char checking_character = raw_input[index], operator_symbol;
        if (checking_character == ' ' || checking_character == '\t') { index++; continue; }
        int operator_length = read_operator_symbol(raw_input, index, operator_symbol);
        if (operator_length > 0) {                                 
            cleaned_equation += operator_symbol;
            index += operator_length;
            continue;
        }
        if (checking_character == '(' || checking_character == ')') { 
            cleaned_equation += checking_character;
            index++;
            continue;
        }
        if (is_letter(checking_character)) {
            int word_end = index;                                   
            while (word_end < (int)raw_input.size() &&
                   (is_letter(raw_input[word_end]) || is_digit(raw_input[word_end])))
                word_end++;
            if (word_end - index > 1) {                          
                cout << "Rejected: variable \"" << raw_input.substr(index, word_end - index)
                     << "\" is longer than 1 character.\n";
                return false;
            }
            cleaned_equation += checking_character;              
            index++;
            continue;
        }
        cout << "Rejected: unknown symbol '" << checking_character << "'.\n";
        return false;
    }
    return true;
}

// check_syntax: checks the ORDER of the tokens with a tiny state machine.
// need_operand is true when the next token must start an operand (a letter,
// '~' or '('); false when an operator or ')' must come next.
bool check_syntax() {
    int open_brackets = 0;           
    bool need_operand = true;
    char previous_token = 0;
    for (int index = 0; index < (int)cleaned_equation.size(); index++) {
        char current_token = cleaned_equation[index];
        if (need_operand) {
            if (current_token == '(') open_brackets++;
            else if (is_letter(current_token)) need_operand = false;
            else if (current_token != '~') {    
                if (is_binary_operator(current_token) &&
                    (is_binary_operator(previous_token) || previous_token == '~'))
                    cout << "Rejected: two operators in a row.\n";
                else
                    cout << "Rejected: missing operand.\n";
                return false;
            }
        } else {
            if (is_binary_operator(current_token)) need_operand = true;
            else if (current_token == ')') {
                if (--open_brackets < 0) {
                    cout << "Rejected: unbalanced parentheses.\n";
                    return false;
                }
            } else {                           
                cout << "Rejected: missing operator between operands.\n";
                return false;
            }
        }
        previous_token = current_token;
    }
    if (need_operand) { cout << "Rejected: missing operand at the end.\n"; return false; }
    if (open_brackets != 0) { cout << "Rejected: unbalanced parentheses.\n"; return false; }
    return true;
}

bool check_constraints() {
    bool already_seen[128] = {false};
    int token_count = 0;
    for (int index = 0; index < (int)cleaned_equation.size(); index++) {
        char current_token = cleaned_equation[index];
        if (current_token == '(' || current_token == ')') continue;
        token_count++;
        if (is_letter(current_token) && current_token != 'T' && current_token != 'F' &&
            !already_seen[(int)current_token]) {
            already_seen[(int)current_token] = true;
            if (variable_count < 4) distinct_variables[variable_count] = current_token;
            variable_count++;
        }
    }
    if (variable_count > 4) {
        cout << "Rejected: more than 4 distinct variables.\n";
        return false;
    }
    if (token_count < 10) {
        cout << "Rejected: equation has " << token_count << " tokens (minimum is 10).\n";
        return false;
    }
    if (token_count > 20) {
        cout << "Rejected: equation has " << token_count << " tokens (maximum is 20).\n";
        return false;
    }
    return check_syntax();
}

//  PART 2: PARSER  (text -> tree), recursive descent
//  Precedence from strongest to weakest:  ~   &   |   >   =
//  Each function handles one level and calls the next stronger level.

int parse_iff();  

int parse_not() {
    char current_token = cleaned_equation[parse_position++];
    if (current_token == '~')                         
        return make_node(NODE_NOT, 0, parse_not(), -1);
    if (current_token == '(') {
        int inner_tree = parse_iff();                  
        parse_position++;                             
        return inner_tree;
    }
    int leaf_type = (current_token == 'T' || current_token == 'F') ? NODE_CONSTANT : NODE_VARIABLE;
    return make_node(leaf_type, current_token, -1, -1);
}

int parse_and() {
    int left_tree = parse_not();
    while (cleaned_equation[parse_position] == '&') {
        parse_position++;
        left_tree = make_node(NODE_AND, 0, left_tree, parse_not());
    }
    return left_tree;
}

int parse_or() {
    int left_tree = parse_and();
    while (cleaned_equation[parse_position] == '|') {
        parse_position++;
        left_tree = make_node(NODE_OR, 0, left_tree, parse_and());
    }
    return left_tree;
}

int parse_implies() {
    int left_tree = parse_or();
    if (cleaned_equation[parse_position] == '>') {
        parse_position++;
        return make_node(NODE_IMPLIES, 0, left_tree, parse_implies());
    }
    return left_tree;
}

int parse_iff() {
    int left_tree = parse_implies();
    while (cleaned_equation[parse_position] == '=') {
        parse_position++;
        left_tree = make_node(NODE_IFF, 0, left_tree, parse_implies());
    }
    return left_tree;
}

//  PART 3: PRINTING AND EVALUATING A TREE  (both recursive)

string tree_to_string(int node_index) {
    const Node& current = node_pool[node_index];
    if (current.node_type <= NODE_CONSTANT) return string(1, current.symbol);
    if (current.node_type == NODE_NOT) return "~" + tree_to_string(current.left_child);
    string operator_text = current.node_type == NODE_AND ? " & "
                         : current.node_type == NODE_OR ? " | "
                         : current.node_type == NODE_IMPLIES ? " -> " : " <-> ";
    return "(" + tree_to_string(current.left_child) + operator_text +
           tree_to_string(current.right_child) + ")";
}
string show_equation(int node_index) {
    string text = tree_to_string(node_index);
    if (node_pool[node_index].node_type >= NODE_AND) text = text.substr(1, text.size() - 2);
    return text;
}

bool evaluate_tree(int node_index) {
    const Node& current = node_pool[node_index];
    if (current.node_type == NODE_CONSTANT) return current.symbol == 'T';
    if (current.node_type == NODE_VARIABLE) {
        for (int index = 0; index < variable_count; index++)
            if (distinct_variables[index] == current.symbol) return variable_values[index];
        return false;
    }
    bool left_value = evaluate_tree(current.left_child);
    if (current.node_type == NODE_NOT) return !left_value;
    bool right_value = evaluate_tree(current.right_child);
    if (current.node_type == NODE_AND) return left_value && right_value;
    if (current.node_type == NODE_OR) return left_value || right_value;
    if (current.node_type == NODE_IMPLIES) return !left_value || right_value;
    return left_value == right_value;                  
}

//  PART 4: THE 13 LAWS
//  Each law function looks ONLY at the node it is given.
//  It returns the index of the replacement tree, or -1 if the law does not fit.

// Law 12 - Biconditional:  p <-> q  ==  (p -> q) AND (q -> p)
int law_biconditional(int node_index) {
    const Node& current = node_pool[node_index];
    if (current.node_type != NODE_IFF) return -1;
    return make_node(NODE_AND, 0,
                     make_node(NODE_IMPLIES, 0, current.left_child, current.right_child),
                     make_node(NODE_IMPLIES, 0, current.right_child, current.left_child));
}
// Law 13 - Contrapositive:  ~p -> ~q  ==  q -> p  (only when BOTH sides are negations)
int law_contrapositive(int node_index) {
    const Node& current = node_pool[node_index];
    if (current.node_type != NODE_IMPLIES ||
        node_pool[current.left_child].node_type != NODE_NOT ||
        node_pool[current.right_child].node_type != NODE_NOT)
        return -1;
    return make_node(NODE_IMPLIES, 0, node_pool[current.right_child].left_child,
                     node_pool[current.left_child].left_child);
}
// Law 11 - Conditional:  p -> q  ==  ~p OR q
int law_conditional(int node_index) {
    const Node& current = node_pool[node_index];
    if (current.node_type != NODE_IMPLIES) return -1;
    return make_node(NODE_OR, 0, make_node(NODE_NOT, 0, current.left_child, -1), current.right_child);
}
// Law 4 - Double Negation:  ~(~p)  ==  p
int law_double_negation(int node_index) {
    const Node& current = node_pool[node_index];
    if (current.node_type == NODE_NOT && node_pool[current.left_child].node_type == NODE_NOT)
        return node_pool[current.left_child].left_child;
    return -1;
}
// Law 5 - Negation (Complement):  p OR ~p == T,  p AND ~p == F
// (also ~T == F and ~F == T, the negation facts for constants)
int law_complement(int node_index) {
    const Node& current = node_pool[node_index];
    if (current.node_type == NODE_NOT && is_true_constant(current.left_child))
        return make_node(NODE_CONSTANT, 'F', -1, -1);
    if (current.node_type == NODE_NOT && is_false_constant(current.left_child))
        return make_node(NODE_CONSTANT, 'T', -1, -1);
    if (current.node_type == NODE_OR && is_negation_of(current.left_child, current.right_child))
        return make_node(NODE_CONSTANT, 'T', -1, -1);
    if (current.node_type == NODE_AND && is_negation_of(current.left_child, current.right_child))
        return make_node(NODE_CONSTANT, 'F', -1, -1);
    return -1;
}
// Law 1 - Identity:  p AND T == p,   p OR F == p   (either side)
int law_identity(int node_index) {
    const Node& current = node_pool[node_index];
    if (current.node_type == NODE_AND) {
        if (is_true_constant(current.left_child)) return current.right_child;
        if (is_true_constant(current.right_child)) return current.left_child;
    }
    if (current.node_type == NODE_OR) {
        if (is_false_constant(current.left_child)) return current.right_child;
        if (is_false_constant(current.right_child)) return current.left_child;
    }
    return -1;
}
// Law 2 - Domination:  p OR T == T,   p AND F == F   (either side)
int law_domination(int node_index) {
    const Node& current = node_pool[node_index];
    if (current.node_type == NODE_OR &&
        (is_true_constant(current.left_child) || is_true_constant(current.right_child)))
        return make_node(NODE_CONSTANT, 'T', -1, -1);
    if (current.node_type == NODE_AND &&
        (is_false_constant(current.left_child) || is_false_constant(current.right_child)))
        return make_node(NODE_CONSTANT, 'F', -1, -1);
    return -1;
}
// Law 3 - Idempotent:  p OR p == p,   p AND p == p
int law_idempotent(int node_index) {
    const Node& current = node_pool[node_index];
    if ((current.node_type == NODE_AND || current.node_type == NODE_OR) &&
        trees_are_same(current.left_child, current.right_child))
        return current.left_child;
    return -1;
}
// Law 10 - Absorption:  p OR (p AND q) == p,   p AND (p OR q) == p  (any order)
int law_absorption(int node_index) {
    const Node& current = node_pool[node_index];
    if (current.node_type != NODE_AND && current.node_type != NODE_OR) return -1;
    int opposite_type = current.node_type == NODE_AND ? NODE_OR : NODE_AND;
    const Node& left_node = node_pool[current.left_child];
    const Node& right_node = node_pool[current.right_child];
    if (right_node.node_type == opposite_type &&
        (trees_are_same(current.left_child, right_node.left_child) ||
         trees_are_same(current.left_child, right_node.right_child)))
        return current.left_child;
    if (left_node.node_type == opposite_type &&
        (trees_are_same(current.right_child, left_node.left_child) ||
         trees_are_same(current.right_child, left_node.right_child)))
        return current.right_child;
    return -1;
}
// Law 9 - De Morgan's:  ~(p AND q) == ~p OR ~q,   ~(p OR q) == ~p AND ~q
int law_de_morgan(int node_index) {
    const Node& current = node_pool[node_index];
    if (current.node_type != NODE_NOT) return -1;
    const Node& inside = node_pool[current.left_child];
    if (inside.node_type != NODE_AND && inside.node_type != NODE_OR) return -1;
    int swapped_type = inside.node_type == NODE_AND ? NODE_OR : NODE_AND;
    return make_node(swapped_type, 0, make_node(NODE_NOT, 0, inside.left_child, -1),
                     make_node(NODE_NOT, 0, inside.right_child, -1));
}
// Law 7 - Associative:  (p op q) op r == p op (q op r)   for AND and OR
// Always groups to the right, so it cannot repeat forever.
int law_associative(int node_index) {
    const Node& current = node_pool[node_index];
    if ((current.node_type == NODE_AND || current.node_type == NODE_OR) &&
        node_pool[current.left_child].node_type == current.node_type) {
        const Node& left_node = node_pool[current.left_child];
        return make_node(current.node_type, 0, left_node.left_child,
                         make_node(current.node_type, 0, left_node.right_child, current.right_child));
    }
    return -1;
}
// Law 6 - Commutative:  p op q == q op p
// Used only to sort two literals alphabetically; once sorted it never fires again.
int law_commutative(int node_index) {
    const Node& current = node_pool[node_index];
    if ((current.node_type == NODE_AND || current.node_type == NODE_OR) &&
        is_literal(current.left_child) && is_literal(current.right_child) &&
        literal_sort_key(current.left_child) > literal_sort_key(current.right_child))
        return make_node(current.node_type, 0, current.right_child, current.left_child);
    return -1;
}
// Law 8 - Distributive:  p OR (q AND r) == (p OR q) AND (p OR r)  (and the dual)

int law_distributive(int node_index) {
    const Node& current = node_pool[node_index];
    if (current.node_type != NODE_AND && current.node_type != NODE_OR) return -1;
    int inner_type = current.node_type == NODE_AND ? NODE_OR : NODE_AND;
    int common_part, first_part, second_part;       // pattern: common op (first inner second)
    if (node_pool[current.right_child].node_type == inner_type) {
        common_part = current.left_child;
        first_part = node_pool[current.right_child].left_child;
        second_part = node_pool[current.right_child].right_child;
    } else if (node_pool[current.left_child].node_type == inner_type) {
        common_part = current.right_child;
        first_part = node_pool[current.left_child].left_child;
        second_part = node_pool[current.left_child].right_child;
    } else return -1;
    bool is_useful = trees_are_same(common_part, first_part) || trees_are_same(common_part, second_part) ||
                     is_negation_of(common_part, first_part) || is_negation_of(common_part, second_part);
    if (!is_useful) return -1;
    return make_node(inner_type, 0, make_node(current.node_type, 0, common_part, first_part),
                     make_node(current.node_type, 0, common_part, second_part));
}

//  PART 5: SIMPLIFICATION ENGINE


// Names of the laws; the position in this list IS the priority (0 = tried first).
const char* law_names[LAW_COUNT] = {
    "Biconditional", "Contrapositive", "Conditional", "Double Negation",
    "Negation (Complement)", "Identity", "Domination", "Idempotent",
    "Absorption", "De Morgan's", "Associative", "Commutative", "Distributive"};

// run_law: runs law number law_index on one node (a simple dispatcher).
int run_law(int law_index, int node_index) {
    switch (law_index) {
        case 0:  return law_biconditional(node_index);
        case 1:  return law_contrapositive(node_index);
        case 2:  return law_conditional(node_index);
        case 3:  return law_double_negation(node_index);
        case 4:  return law_complement(node_index);
        case 5:  return law_identity(node_index);
        case 6:  return law_domination(node_index);
        case 7:  return law_idempotent(node_index);
        case 8:  return law_absorption(node_index);
        case 9:  return law_de_morgan(node_index);
        case 10: return law_associative(node_index);
        case 11: return law_commutative(node_index);
        default: return law_distributive(node_index);
    }
}

// apply_law_anywhere: searches the whole tree (top first, then left, then
// right) for the FIRST place where the law fits. If found, it rebuilds the path
// from the root down to that place and returns the new root; otherwise -1.

int apply_law_anywhere(int law_index, int node_index) {
    int new_tree = run_law(law_index, node_index);
    if (new_tree >= 0) return new_tree;                           
    Node current = node_pool[node_index];                       
    if (current.left_child >= 0) {
        new_tree = apply_law_anywhere(law_index, current.left_child);
        if (new_tree >= 0)                                        
            return make_node(current.node_type, current.symbol, new_tree, current.right_child);
    }
    if (current.right_child >= 0) {
        new_tree = apply_law_anywhere(law_index, current.right_child);
        if (new_tree >= 0)                                
            return make_node(current.node_type, current.symbol, current.left_child, new_tree);
    }
    return -1;
}

int main() {
    string input_line;
    cout << "Enter equation: ";
    getline(cin, input_line);
    if (!scan_input(input_line) || !check_constraints()) return 0;   

    int original_tree = parse_iff();
    int current_tree = original_tree;
    cout << "Original: " << show_equation(current_tree) << "\n";

    // Simplify: each round, take the highest-priority law that fits ANYWHERE.
    // Print the step, then start again from the top. Stop when no law fits.
    int step_number = 0;
    bool something_changed = true;
    while (something_changed && step_number < MAX_STEPS) {
        something_changed = false;
        for (int law_index = 0; law_index < LAW_COUNT && !something_changed; law_index++) {
            int new_tree = apply_law_anywhere(law_index, current_tree);
            if (new_tree >= 0) {
                current_tree = new_tree;
                step_number++;
                something_changed = true;
                cout << "Step " << step_number << ": " << show_equation(current_tree)
                     << "    [" << law_names[law_index] << "]\n";
            }
        }
    }
    if (step_number == MAX_STEPS) cout << "(stopped: step limit reached)\n";
    cout << "Final: " << show_equation(current_tree) << "\n";

    // Truth tables: try all 2^variable_count combinations and compare both equations.
    cout << "\nTruth table:\n";
    for (int column = 0; column < variable_count; column++) cout << distinct_variables[column] << " ";
    cout << "| Original | Simplified\n";
    bool tables_equal = true;
    for (int row = 0; row < (1 << variable_count); row++) {
        for (int column = 0; column < variable_count; column++) {
            variable_values[column] = (row >> (variable_count - 1 - column)) & 1;  // first variable = leftmost bit
            cout << (variable_values[column] ? "T " : "F ");
        }
        bool original_value = evaluate_tree(original_tree);
        bool simplified_value = evaluate_tree(current_tree);
        cout << "|    " << (original_value ? "T" : "F") << "     |     "
             << (simplified_value ? "T" : "F") << "\n";
        if (original_value != simplified_value) tables_equal = false;
    }
    cout << "Truth-table check: " << (tables_equal ? "EQUIVALENT" : "NOT EQUIVALENT") << "\n";
    return 0;
}