#include <iostream>
#include <string>
#include <map>
#include <vector>
#include <cmath>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <memory>
#include <set>
#include <limits>

using namespace std;

// ==================== ФОРМАТИРОВАНИЕ ВЫВОДА ====================
string formatDouble(double val) {
    if (std::isinf(val)) return "inf";
    if (std::isnan(val)) return "nan";
    if (val == 0.0) val = 0.0; // Убираем -0
    
    ostringstream oss;
    oss << val; // Стандартный вывод без принудительных нулей
    string s = oss.str();
    
    // Убираем trailing zeros
    size_t dot = s.find('.');
    if (dot != string::npos) {
        size_t last = s.find_last_not_of('0');
        if (last != string::npos && last > dot) s = s.substr(0, last + 1);
        else if (last == dot) s = s.substr(0, last);
    }
    return s;
}

// ==================== БАЗОВЫЙ КЛАСС ====================
class Expression {
public:
    virtual ~Expression() = default;
    virtual double evaluate(const map<string, double>& vars) const = 0;
    virtual shared_ptr<Expression> derivative(const string& var) const = 0;
    virtual string toString() const = 0;
    virtual bool isConstant() const { return false; }
    virtual double getConstantValue() const { return 0.0; }
};

using ExprPtr = shared_ptr<Expression>;

// ==================== ЧИСЛО ====================
class Number : public Expression {
    double value;
public:
    Number(double v) : value(v) {}
    double evaluate(const map<string, double>&) const override { return value; }
    ExprPtr derivative(const string&) const override { return make_shared<Number>(0.0); }
    bool isConstant() const override { return true; }
    double getConstantValue() const override { return value; }
    string toString() const override {
        ostringstream oss;
        oss << fixed << setprecision(6) << value;
        string s = oss.str();
        size_t dot = s.find('.');
        if (dot != string::npos) {
            size_t last = s.find_last_not_of('0');
            if (last != string::npos && last > dot) s = s.substr(0, last + 1);
            else if (last == dot) s = s.substr(0, last);
        }
        return s;
    }
};

// ==================== ПЕРЕМЕННАЯ ====================
class Variable : public Expression {
    string name;
public:
    Variable(const string& n) : name(n) {}
    double evaluate(const map<string, double>& vars) const override {
        auto it = vars.find(name);
        if (it == vars.end()) throw runtime_error("Unknown variable: " + name);
        return it->second;
    }
    ExprPtr derivative(const string& var) const override {
        return (name == var) ? make_shared<Number>(1.0) : make_shared<Number>(0.0);
    }
    string toString() const override { return name; }
};

// ==================== ФУНКЦИЯ ====================
class Function;

class BinaryOp : public Expression {
    char op;
    ExprPtr left, right;
public:
    BinaryOp(char o, ExprPtr l, ExprPtr r) : op(o), left(l), right(r) {}
       double evaluate(const map<string, double>& vars) const override {
        double l = left->evaluate(vars);
        double r = right->evaluate(vars);
        switch(op) {
            case '+': return l + r;
            case '-': return l - r;
            case '*': return l * r;
            case '/': return l / r;  // C++ сам вернёт inf при делении на 0
            case '^': return pow(l, r);
        }
        return 0;
    }
    ExprPtr derivative(const string& var) const override;
    string toString() const override { return "(" + left->toString() + " " + op + " " + right->toString() + ")"; }
    char getOp() const { return op; }
    ExprPtr getLeft() const { return left; }
    ExprPtr getRight() const { return right; }
};

class UnaryOp : public Expression {
    char op;
    ExprPtr expr;
public:
    UnaryOp(char o, ExprPtr e) : op(o), expr(e) {}
    double evaluate(const map<string, double>& vars) const override {
        double val = expr->evaluate(vars);
        return (op == '+') ? val : -val;
    }
    ExprPtr derivative(const string& var) const override {
        ExprPtr d = expr->derivative(var);
        if (op == '-') return make_shared<BinaryOp>('*', make_shared<Number>(-1), d);
        return d;
    }
    string toString() const override { return "(" + string(1, op) + expr->toString() + ")"; }
};

class Function : public Expression {
    string name;
    ExprPtr arg;
    static string toLower(string s) { transform(s.begin(), s.end(), s.begin(), ::tolower); return s; }
public:
    Function(const string& n, ExprPtr a) : name(toLower(n)), arg(a) {}
    double evaluate(const map<string, double>& vars) const override {
        double v = arg->evaluate(vars);
        if (name == "sin") return sin(v);
        if (name == "cos") return cos(v);
        if (name == "tan") return tan(v);
        if (name == "asin") return asin(v);
        if (name == "acos") return acos(v);
        if (name == "atan") return atan(v);
        if (name == "exp") return exp(v);
        if (name == "log") return log(v);
        if (name == "sqrt") return sqrt(v);
        throw runtime_error("Unknown function: " + name);
    }
    ExprPtr derivative(const string& var) const override {
        ExprPtr d = arg->derivative(var);
        if (name == "sin") return make_shared<BinaryOp>('*', make_shared<Function>("cos", arg), d);
        if (name == "cos") return make_shared<BinaryOp>('*', make_shared<BinaryOp>('*', make_shared<Number>(-1), make_shared<Function>("sin", arg)), d);
        if (name == "tan") return make_shared<BinaryOp>('*', make_shared<BinaryOp>('/', make_shared<Number>(1), make_shared<BinaryOp>('^', make_shared<Function>("cos", arg), make_shared<Number>(2))), d);
        if (name == "exp") return make_shared<BinaryOp>('*', make_shared<Function>("exp", arg), d);
        if (name == "log") return make_shared<BinaryOp>('*', make_shared<BinaryOp>('/', make_shared<Number>(1), arg), d);
        if (name == "sqrt") return make_shared<BinaryOp>('*', make_shared<BinaryOp>('/', make_shared<Number>(1), make_shared<BinaryOp>('*', make_shared<Number>(2), make_shared<Function>("sqrt", arg))), d);
        if (name == "asin") return make_shared<BinaryOp>('*', make_shared<BinaryOp>('/', make_shared<Number>(1), make_shared<Function>("sqrt", make_shared<BinaryOp>('-', make_shared<Number>(1), make_shared<BinaryOp>('^', arg, make_shared<Number>(2))))), d);
        if (name == "acos") return make_shared<BinaryOp>('*', make_shared<BinaryOp>('/', make_shared<Number>(-1), make_shared<Function>("sqrt", make_shared<BinaryOp>('-', make_shared<Number>(1), make_shared<BinaryOp>('^', arg, make_shared<Number>(2))))), d);
        if (name == "atan") return make_shared<BinaryOp>('*', make_shared<BinaryOp>('/', make_shared<Number>(1), make_shared<BinaryOp>('+', make_shared<Number>(1), make_shared<BinaryOp>('^', arg, make_shared<Number>(2)))), d);
        return make_shared<Number>(0);
    }
    string toString() const override { return name + "(" + arg->toString() + ")"; }
    const string& getName() const { return name; }
    ExprPtr getArg() const { return arg; }
};

ExprPtr BinaryOp::derivative(const string& var) const {
    ExprPtr dl = left->derivative(var);
    ExprPtr dr = right->derivative(var);
    if (op == '+') return make_shared<BinaryOp>('+', dl, dr);
    if (op == '-') return make_shared<BinaryOp>('-', dl, dr);
    if (op == '*') return make_shared<BinaryOp>('+', make_shared<BinaryOp>('*', dl, right), make_shared<BinaryOp>('*', left, dr));
    if (op == '/') return make_shared<BinaryOp>('/', make_shared<BinaryOp>('-', make_shared<BinaryOp>('*', dl, right), make_shared<BinaryOp>('*', left, dr)), make_shared<BinaryOp>('^', right, make_shared<Number>(2)));
    if (op == '^') {
        if (right->isConstant()) {
            double n = right->getConstantValue();
            if (n == 0) return make_shared<Number>(0);
            return make_shared<BinaryOp>('*', make_shared<BinaryOp>('*', make_shared<Number>(n), make_shared<BinaryOp>('^', left, make_shared<Number>(n-1))), dl);
        }
        return make_shared<BinaryOp>('*', make_shared<BinaryOp>('^', left, right), make_shared<BinaryOp>('+', make_shared<BinaryOp>('*', dr, make_shared<Function>("log", left)), make_shared<BinaryOp>('*', right, make_shared<BinaryOp>('/', dl, left))));
    }
    return make_shared<Number>(0);
}

ExprPtr simplify(ExprPtr e) {
    if (dynamic_pointer_cast<Number>(e) || dynamic_pointer_cast<Variable>(e)) return e;
    
    if (auto b = dynamic_pointer_cast<BinaryOp>(e)) {
        ExprPtr nl = simplify(b->getLeft());
        ExprPtr nr = simplify(b->getRight());
        char op = b->getOp();
        
        // Сворачиваем константы
        if (nl->isConstant() && nr->isConstant()) {
            double l = nl->getConstantValue(), r = nr->getConstantValue();
            if (op == '+') return make_shared<Number>(l + r);
            if (op == '-') return make_shared<Number>(l - r);
            if (op == '*') return make_shared<Number>(l * r);
            if (op == '/' && abs(r) > 1e-9) return make_shared<Number>(l / r);
            if (op == '^') return make_shared<Number>(pow(l, r));
        }
        
        //  Убираем степень 1: (x ^ 1) -> x
        if (op == '^' && nr->isConstant() && nr->getConstantValue() == 1.0) return nl;

        // Алгебраические упрощения
        if (op == '+' && nl->isConstant() && nl->getConstantValue() == 0) return nr;
        if (op == '*' && nl->isConstant() && nl->getConstantValue() == 0) return nl;
        if (op == '*' && nl->isConstant() && nl->getConstantValue() == 1) return nr;
        if (op == '*' && nr->isConstant() && nr->getConstantValue() == 1) return nl;
        
        return make_shared<BinaryOp>(op, nl, nr);
    }
    
    if (auto f = dynamic_pointer_cast<Function>(e)) {
        return make_shared<Function>(f->getName(), simplify(f->getArg()));
    }
    return e;
}

// ==================== ТОКЕНИЗАТОР ====================
enum TokenType { NUM, VAR, OP, LP, RP, END, INV };
struct Token { TokenType type; string val; Token(TokenType t=END, string v=""):type(t),val(v){} };

class Tokenizer {
    string s; size_t pos;
public:
    Tokenizer(string str):s(str),pos(0){}
    void skip() { while(pos<s.size() && isspace(s[pos])) pos++; }
    bool eof() { skip(); return pos>=s.size(); }
    Token next() {
        skip(); if(pos>=s.size()) return Token(END);
        char c = s[pos];
        if(isdigit(c) || (c=='.' && pos+1<s.size() && isdigit(s[pos+1]))) {
            size_t start=pos; bool dot=false;
            while(pos<s.size() && (isdigit(s[pos]) || (s[pos]=='.' && !dot))) { if(s[pos]=='.') dot=true; pos++; }
            return Token(NUM, s.substr(start, pos-start));
        }
          // Идентификатор
if(isalpha(c) || c=='_') {
    size_t start=pos;
    while(pos<s.size() && (isalnum(s[pos]) || s[pos]=='_')) pos++;
    string name = s.substr(start, pos-start);
    //  Приводим к нижнему регистру, чтобы SiN = sin
    transform(name.begin(), name.end(), name.begin(), ::tolower);
    return Token(VAR, name);
}



        if(string("+-*/^").find(c) != string::npos) { pos++; return Token(OP, string(1,c)); }
        if(c=='(') { pos++; return Token(LP); }
        if(c==')') { pos++; return Token(RP); }
        pos++; return Token(INV, string(1,c));
    }
};

// ==================== ПАРСЕР ====================
class Parser {
    Tokenizer& tok; Token cur;
    set<string> funcs = {"sin","cos","tan","asin","acos","atan","exp","log","sqrt"};
    void next() { cur = tok.next(); }
public:
    Parser(Tokenizer& t):tok(t){ next(); }
    ExprPtr parse() { ExprPtr res = parseExpr(); if(cur.type != END) throw runtime_error("Syntax error"); return res; }
    ExprPtr parseExpr() {
        ExprPtr l = parseTerm();
        while(cur.type==OP && (cur.val=="+"||cur.val=="-")) { char op=cur.val[0]; next(); l = make_shared<BinaryOp>(op, l, parseTerm()); }
        return l;
    }
    ExprPtr parseTerm() {
        ExprPtr l = parseUnary();
        while(cur.type==OP && (cur.val=="*"||cur.val=="/")) { char op=cur.val[0]; next(); l = make_shared<BinaryOp>(op, l, parseUnary()); }
        return l;
    }
    ExprPtr parseUnary() {
        if(cur.type==OP && (cur.val=="+"||cur.val=="-")) { char op=cur.val[0]; next(); return make_shared<UnaryOp>(op, parseUnary()); }
        return parsePow();
    }
    ExprPtr parsePow() {
        ExprPtr base = parsePrimary();
        if(cur.type==OP && cur.val=="^") { next(); return make_shared<BinaryOp>('^', base, parseUnary()); }
        return base;
    }
    ExprPtr parsePrimary() {
        if(cur.type==NUM) { double v = stod(cur.val); next(); return make_shared<Number>(v); }
        if(cur.type==VAR) {
            string name = cur.val; next();
            if(cur.type==LP && funcs.count(name)) {
                next(); ExprPtr arg = parseExpr();
                if(cur.type!=RP) throw runtime_error("Expected ')'"); next();
                return make_shared<Function>(name, arg);
            }
            return make_shared<Variable>(name);
        }
        if(cur.type==LP) { next(); ExprPtr res = parseExpr(); if(cur.type!=RP) throw runtime_error("Expected ')'"); next(); return res; }
        throw runtime_error("Unexpected token: " + cur.val);
    }
};

// Функция умного вывода чисел
void smartPrint(double val) {
    if (std::isinf(val)) { cout << (val < 0 ? "-inf" : "inf") << "\n"; return; }
    if (std::isnan(val)) { cout << "nan" << "\n"; return; }
    
    // Жёсткая проверка на отрицательный ноль
    if (val == 0.0) {
        if (std::signbit(val)) cout << "-0\n";
        else cout << "0\n";
        return;
    }
    
    std::cout.unsetf(std::ios::floatfield);
    std::cout << val << "\n";
}
// ==================== MAIN ====================
int main() {
    try {
        string cmd; if(!(cin >> cmd)) return 0;
        int n; cin >> n;
        vector<string> vars(n); map<string, double> values;
        for(int i=0; i<n; ++i) cin >> vars[i];
        for(int i=0; i<n; ++i) { double v; cin >> v; values[vars[i]] = v; }
        cin.ignore(256, '\n');
        string exprStr; getline(cin, exprStr);
        Tokenizer tok(exprStr); Parser parser(tok);
        ExprPtr root = parser.parse();
        
        if(cmd == "evaluate") { 
    smartPrint(root->evaluate(values)); 
}
        else if(cmd == "derivative") { 
            if(n==0) { cout << "ERROR No vars" << endl; return 1; } 
            cout << simplify(root->derivative(vars[0]))->toString() << endl; 
        }
        else if(cmd == "evaluate_derivative") { 
    if(n==0) { cout << "ERROR No vars" << endl; return 1; } 
    smartPrint(root->derivative(vars[0])->evaluate(values)); 
}
    } catch(exception& e) {
        string msg = e.what(); if(msg.find("ERROR") != 0) cout << "ERROR " << msg << endl; else cout << msg << endl;
    }
    return 0;
}
