#include <iostream>
#include <string>
#include <vector>
#include <cctype>
#include <algorithm>

using namespace std;

enum TokenType { NUM, VAR, OP, LP, RP, END, INV };

struct Token {
    TokenType type;
    string value;
    Token(TokenType t = END, const string& v = "") : type(t), value(v) {}
};

class Tokenizer {
    string s;
    size_t pos;
public:
    Tokenizer(const string& str) : s(str), pos(0) {}
    
    void skip() { while (pos < s.size() && isspace(s[pos])) pos++; }
    
    Token next() {
        skip();
        if (pos >= s.size()) return Token(END);
        
        char c = s[pos];
        
 
        if (isdigit(c)) {
            size_t start = pos;
            bool hasDot = false;
            
            // Читаем пока встречаются цифры или точка
            while (pos < s.size()) {
                char current = s[pos];
                if (isdigit(current)) {
                    pos++;
                } else if (current == '.' && !hasDot) {
                    hasDot = true;
                    pos++;
                } else {
                    break; // Встретили что-то другое (букву, оператор и т.д.)
                }
            }
            
            string numberStr = s.substr(start, pos - start);
            
            if (numberStr.back() == '.') return Token(INV, numberStr);
            
        
            if (numberStr.size() > 1 && numberStr[0] == '0' && numberStr[1] != '.') {
                 return Token(INV, numberStr);
            }
            
        
            if (pos < s.size() && isalpha(s[pos])) {
                 return Token(INV, numberStr); 
            }

            return Token(NUM, numberStr);
        }
        
        if (isalpha(c) || c == '_') {
            size_t start = pos;
            while (pos < s.size() && (isalnum(s[pos]) || s[pos] == '_')) {
                pos++;
            }
            string name = s.substr(start, pos - start);
            transform(name.begin(), name.end(), name.begin(), ::tolower);
            return Token(VAR, name);
        }
        
        if (string("+-*/^").find(c) != string::npos) {
            pos++;
            return Token(OP, string(1, c));
        }
        if (c == '(') { pos++; return Token(LP, "("); }
        if (c == ')') { pos++; return Token(RP, ")"); }
        
        // ==================== НЕИЗВЕСТНЫЙ СИМВОЛ ====================
        pos++;
        return Token(INV, string(1, c));
    }
};

int main() {
    string expression;
    getline(cin, expression);
    
    Tokenizer lexer(expression);
    
    try {
        vector<string> tokens;
        Token tok = lexer.next();
        
        while (tok.type != END) {
            if (tok.type == INV) {
                cout << "ERROR" << endl;
                return 0;
            }
            tokens.push_back(tok.value);
            tok = lexer.next();
        }
        
        for (const string& t : tokens) {
            cout << t << endl;
        }
        
    } catch (...) {
        cout << "ERROR" << endl;
    }
    
    return 0;
}
