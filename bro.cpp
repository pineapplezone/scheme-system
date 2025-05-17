#include <string.h>
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stack>
#include <string>
#include <vector>

using namespace std;
struct Token {
    int line;
    int column;
    int totalline;
    bool isquote = false;
    string token;
    string type;
};
struct TreeNode {
    string token;
    string type;
    bool errorOccur;
    struct TreeNode* left;
    struct TreeNode* right;
};
struct Symbol {
    string name;
    struct TreeNode* myValue;
};
static TreeNode* realHead;
vector<Symbol> gSymbolPool;
vector<Token> gtoken;
vector<string> a;
vector<string> b;
int total_line = 2;
int start_sexp;
int end_sexp;
int now_token = 0;  //??????m
int now_line = 1;
int now_columnn = 1;
bool finish = false;
ifstream datafile("789.txt");
//-----------------------------PL1------------------------------------
void Put_in_Token(string s, int i);
void Put_in_Token_forErrorstring(string s, int i);
bool Isnum(string str);
bool isWhiteSpace(char c);
bool Havedot(string s);
bool Isstringnum(string str);
void Whitespace(string& s, char c);
void Doublequote(string& s, char c, bool& a);
void Paren(string& s, char c, int& pcnt);
void Escapequote(string& s, char c);
void Semicolonquote(string& s, char c);
void Dotquote(string& s, char c);
void Singlequote(string& s, char c, bool isdoublequote);
string Check_tokentype(string s);
void Check_Cout(int& i);
void Tokenize();
int SExptest(int now_token);
void CheckToken();
int PrintToken(int i);
int PrintError(int i, int k);
//-----------------------------PL1-----------------------------------

//-----------------------------PL1-----------------------------------

void Put_in_Token(string s, int i) {
    Token temp;
    temp.line = now_line;
    temp.column = i;
    temp.token = s;
    temp.type = Check_tokentype(s);
    temp.totalline = total_line;
    gtoken.push_back(temp);
}
void Put_in_Token_forErrorstring(string s, int i) {
    Token temp;
    temp.line = now_line;
    temp.column = i;
    temp.token = s;
    temp.type = "ERROR";
    temp.totalline = total_line;
    gtoken.push_back(temp);
}
bool Isnum(string str) {
    if (str[0] == '1' || str[0] == '2' || str[0] == '3' || str[0] == '4' ||
        str[0] == '8' || str[0] == '7' || str[0] == '6' || str[0] == '5' ||
        str[0] == '9' || str[0] == '0' || str[0] == '.' || str[0] == '+' ||
        str[0] == '-') return true;
    return false;
}
bool isWhiteSpace(char c) {
    return (c == ' ' || c == '\t' || c == '\n');
}
bool Havedot(string s) {
    for (int i = 0; i < s.size(); i++)
        if (s[i] == '.') return true;
    return false;
}
bool Isstringnum(string str) {
    int dot = 0;
    if (str == "-." || str == "+." || str == "." || str == "+" || str == "-")
        return false;
    if (str[0] == '+' || str[0] == '-' || str[0] == '.') {
        for (int i = 1; i < str.size(); i++) {
            char c = str[i];
            if (!isdigit(c) && c != '.')
                return false;
            if (c == '.') {
                dot++;
                if (dot > 1)
                    return false;
            }
        }
    }

    else if (str[0] != '+' && str[0] != '-' && str[0] != '.') {
        for (int i = 1; i < str.size(); i++) {
            char c = str[i];
            if (!isdigit(c) && c != '.')
                return false;
            if (c == '.') {
                dot++;
                if (dot > 1)
                    return false;
            }
        }
    }
    return true;
}
void Whitespace(string& s, char c) {
    if (s.length() > 0) {
        int i = now_columnn - 1;
        Put_in_Token(s, i);
        s.clear();
    }
    if (c == '\n') {
        total_line = total_line + 1;
        now_columnn = 1;
    }
}
void Doublequote(string& s, char c, bool& a) {
    if (a == false) {
        if (s.size() != 0) {
            Put_in_Token(s, now_columnn);
            s.clear();
        }
        s.push_back(c);
        a = true;
    }

    else {
        a = false;
        s.push_back(c);
        Put_in_Token(s, now_columnn);
        s.clear();
    }
}
void Paren(string& s, char c, int& pcnt) {
    int left_paren = total_line;
    bool addLine = false;
    if (s.size() > 0) {
        int k = now_columnn - 1;
        Put_in_Token(s, k);
        s.clear();
    }

    s.push_back(c);
    if (c == ')') {
        Put_in_Token(s, now_columnn);
        s.clear();
        return;
    }
    char temp;
    while (datafile.peek() == ' ' || datafile.peek() == '\n' || datafile.peek() == '\t') {
        datafile.get(temp);
        now_columnn++;
        if (temp == '\n') {
            total_line = total_line + 1;
            now_columnn = 1;
            addLine = true;
        }
    }

    if (datafile.peek() == ')' && c == '(' && addLine == false) {
        datafile.get(c);
        now_columnn++;
        s = "nil";
        Put_in_Token(s, now_columnn);
        ;
        s.clear();
        return;
    } else if (datafile.peek() == ')' && c == '(' && addLine == true) {
        int save_now = total_line;
        total_line = left_paren;
        datafile.get(c);
        now_columnn++;
        now_columnn++;
        s = "nil";
        total_line++;
        Put_in_Token(s, now_columnn);
        s.clear();
        total_line = save_now;
        addLine = false;
        return;
    } else if (datafile.peek() != ')' && c == '(' && addLine == true) {
        total_line = total_line - 1;
        Put_in_Token(s, now_columnn);
        s.clear();
        total_line = total_line + 1;
        return;
    }

    Put_in_Token(s, now_columnn);
    s.clear();
}
void Escapequote(string& s, char c, bool isdoubleq) {
    if (isdoubleq == true && datafile.peek() == '\"' && c == '\\')
        datafile.get(c), now_columnn++, s.push_back(c);
    else if (datafile.peek() == '\\' || datafile.peek() == '\"' || datafile.peek() == '\'')
        datafile.get(c), now_columnn++, s.push_back(c);
    else if (datafile.peek() == 'n' && isdoubleq == true)
        s.push_back('\n'), datafile.get(c), now_columnn++;
    else if (datafile.peek() == 't' && isdoubleq == true)
        s.push_back('\t'), datafile.get(c), now_columnn++;
    else if (datafile.peek() == 't' || datafile.peek() == 'n') {
        Put_in_Token(s, now_columnn);
        ;
        s.clear();
        s.push_back(c), datafile.get(c), now_columnn++, s.push_back(c);
        Put_in_Token(s, now_columnn);
        ;
        s.clear();
    }

    else {
        s.push_back(c);
    }
}
void Semicolonquote(string& s, char c) {
    if (s.size() > 0)
        Put_in_Token(s, now_columnn), s.clear();
    while (c != '\n') {
        if (!datafile) break;
        datafile.get(c);
        now_columnn++;
    }
    total_line = total_line + 1;
    now_columnn = 1;
}
void Dotquote(string& s, char c) {
    if (s.size() == 0 && isWhiteSpace(datafile.peek()) == true) {
        s.push_back(c);

        Put_in_Token(s, now_columnn);
        ;
        s.clear();
    }

    else
        s.push_back(c);
}
void Singlequote(string& s, char c, bool isdoublequote) {
    if (isdoublequote == false) {
        if (s.size() > 0) {
            Put_in_Token(s, now_columnn);
            ;
            s.clear();
        }

        s.push_back(c);
        Put_in_Token(s, now_columnn);
        ;
        s.clear();
    } else if (isdoublequote == true) {
        s.push_back(c);
    }
}
string Check_tokentype(string s) {
    if (s.compare("t") == 0 || s.compare("#t") == 0)
        return "T";
    else if (s.compare("()") == 0 || s.compare("#f") == 0 || s.compare("nil") == 0)
        return "NIL";
    else if (Isnum(s) == true && Isstringnum(s) == true && Havedot(s) == false) {
        return "INT";
    }

    else if (Isnum(s) == true && Isstringnum(s) == true && Havedot(s) == true) {
        return "FLOAT";
    } else if (s[0] == '\"' && s[s.size() - 1] == '\"') {
        return "STRING";
    } else if (s.compare("(") == 0) {
        return "LEFT-PAREN";
    } else if (s.compare(")") == 0) {
        return "RIGHT-PAREN";
    } else if (s.compare("'") == 0 || s.compare("quote") == 0) {
        return "QUOTE";
    } else if (s.compare(".") == 0) {
        return "DOT";
    } else
        return "SYMBOL";
}
void Tokenize() {
    int pcnt = 0;
    string s = string();
    getline(datafile, s);
    s.clear();

    bool isdoublequote = false;
    while (datafile) {
        char c;
        datafile.get(c);
        now_columnn++;
        if (!datafile)
            break;

        else if (isWhiteSpace(c) && isdoublequote == false) {
            Whitespace(s, c);
        }

        else if (c == '\\') {
            Escapequote(s, c, isdoublequote);
        } else if (c == '"') {
            Doublequote(s, c, isdoublequote);
        } else if (c == '\n' && isdoublequote == true) {  // NO CLOSING QUOTE ERROR seems to be working properly
            isdoublequote = false;                        // to find the hole line and gets the EOL column
            Put_in_Token_forErrorstring(s, now_columnn);
            total_line = total_line + 1;
            now_columnn = 1;
            s.clear();
        } else if ((c == '(' || c == ')') && isdoublequote == false) {
            Paren(s, c, pcnt);
        } else if (c == ';' && isdoublequote == false) {
            Semicolonquote(s, c);
        } else if (c == '.' && isdoublequote == false) {
            Dotquote(s, c);
        } else if (c == '\'') {
            Singlequote(s, c, isdoublequote);
        } else
            s.push_back(c);  // add the current char to the buffer
    }
}
int SExptest(int now_token) {
    // cout <<"start \t"<<gtoken[now_token].token<<"\t"<<now_token<<endl;
    if (now_token == gtoken.size()) {
        return -now_token;
    } else if (gtoken[now_token].type == "SYMBOL" || gtoken[now_token].type == "INT" ||
               gtoken[now_token].type == "FLOAT" || gtoken[now_token].type == "STRING" ||
               gtoken[now_token].type == "NIL" || gtoken[now_token].type == "T" || gtoken[now_token].type == "FUNTION") {
        return now_token;
    } else if (gtoken[now_token].type == "LEFT-PAREN") {
        while (1) {
            // cout<<"in while\t"<<now_token<<endl;
            if ((now_token = SExptest(now_token + 1)) >= 0) {
                if (gtoken[now_token + 1].type == "DOT") {
                    now_token = now_token + 1;
                    // cout<<"in dot\t"<<now_token<<endl;
                    if ((now_token = SExptest(now_token + 1)) >= 0) {
                        now_token = now_token + 1;
                        // cout<<"in dot Exp\t"<<now_token<<endl;
                        if (gtoken[now_token].type == "RIGHT-PAREN") {
                            // cout<<"up right Exp\t"<<now_token<<endl;
                            return now_token;
                        } else {
                            // cout<<"down right Exp\t"<<now_token<<endl;
                            return -now_token;
                        }
                    } else {
                        // cout<<"not in dot Exp\t"<<now_token<<endl;
                        return now_token;
                    }
                }
                now_token = now_token + 1;
                if (gtoken[now_token].type == "RIGHT-PAREN") {
                    // cout<<"in right \t"<<now_token<<endl;
                    return now_token;
                } else {
                    now_token = now_token - 1;
                    continue;
                }
            } else {
                return now_token;
            }
        }
    } else if (gtoken[now_token].type == "QUOTE") {
        // cout<<"in quote \t"<<now_token<<endl;
        return SExptest(now_token + 1);

    } else {
        // cout<<"aaaaaa"<<endl;
        return -now_token;
    }
}
void CheckToken() {
    for (int i = 0; i < gtoken.size(); i++) {
        if (gtoken[i].token.compare("t") == 0 || gtoken[i].token.compare("#t") == 0)
            gtoken[i].token = "#t";
        else if (gtoken[i].token.compare("()") == 0 || gtoken[i].token.compare("#f") == 0) {
            gtoken[i].token = "nil";
        } else if (Isnum(gtoken[i].token) == true && Isstringnum(gtoken[i].token) == true && Havedot(gtoken[i].token) == false) {
            string temp = gtoken[i].token;
            stringstream ss;
            int a = atoi(temp.c_str());
            ss << a;
            gtoken[i].token = ss.str();
        }

        else if (Isnum(gtoken[i].token) == true && Isstringnum(gtoken[i].token) == true && Havedot(gtoken[i].token) == true) {
            float f = atof(gtoken[i].token.c_str());
            char temp[30];
            sprintf(temp, "%.3f", f);
            string myString(temp);
            gtoken[i].token = myString;

        } else
            ;
    }
}
int PrintError(int i, int k) {  // i = start k =end
    int same_line_token = 0;
    int fuck = gtoken[i].totalline - gtoken[i - 1].totalline;
    int shit = gtoken[i].column - gtoken[i - 1].column;  // because read back of the token
    int start_line = gtoken[i].totalline;
    int start_column = gtoken[i].column;
    int error_line = gtoken[k].totalline;
    int error_column = gtoken[k].column;
    int target_line;
    int target_column;
    string error_print;
    if (i == k && gtoken[i - 1].totalline != gtoken[i].totalline) {  // only one in line
        target_line = fuck;
        target_column = error_column - 1;
    } else if (i == k && gtoken[i - 1].totalline == gtoken[i].totalline) {  // not only one
        target_line = 1;
        target_column = shit;
    } else if (i != k && start_line == error_line) {
        target_column = error_column - start_column - gtoken[k].token.size() + shit;
        target_line = 1;
    } else if (i != k && gtoken[i - 1].totalline != gtoken[i].totalline) {  // last sexp finish that line
        target_column = error_column - gtoken[k].token.size();
        target_line = error_line - start_line + fuck;
    } else if (i != k && gtoken[i - 1].totalline == gtoken[i].totalline) {
        target_column = error_column - gtoken[k].token.size();
        target_line = error_line - start_line + fuck + 1;
    } else {  // not even in
        cout << "fuck this ERROR";
        target_column = error_column - gtoken[k].token.size();
        target_line = error_line - start_line + fuck;
    }

    if (gtoken[k].type.compare("ERROR") == 0) {
        if (i != k) target_column = target_column + gtoken[k].token.size() - 1 ;
        // if(i == k &&gtoken[i-1].totalline != gtoken[i].totalline) target_line = target_line+fuck;
        cout << "ERROR (no closing quote) : END-OF-LINE encountered at Line " << target_line;
        cout << " Column " << target_column << endl;
    } else if (gtoken[k].type.compare("DOT") == 0) {  // need fix
        if (i != k && gtoken[i].totalline == gtoken[k].totalline)
            target_column = target_column + 1;
        if (i != k && gtoken[k - 1].type.compare("DOT") == 0) {  // dot
            // cout <<gtoken[k-1].type<<endl;
            // cout << start_line<<"\t"<<start_column<<endl;
            // cout << error_line<<"\t"<<error_column<<endl;
            cout << "ERROR (unexpected token) : atom or '(' expected when token at Line " << target_line;
            cout << " Column " << target_column << " is >>" << gtoken[k].token << "<<" << endl;
        } else if (i != k && gtoken[k - 1].type.compare("LEFT-PAREN") == 0) {  // left parent
            // cout <<gtoken[k-1].type<<endl;
            // cout << start_line<<"\t"<<start_column<<endl;
            // cout << error_line<<"\t"<<error_column<<endl;
            cout << "ERROR (unexpected token) : atom or '(' expected when token at Line " << target_line;
            cout << " Column " << target_column << " is >>" << gtoken[k].token << "<<" << endl;
        } else if (i != k && gtoken[k - 1].type.compare("RIGHT-PAREN") == 0) {  // Right parent
            // cout <<gtoken[k-1].type<<endl;
            // cout << start_line<<"\t"<<start_column<<endl;
            // cout << error_line<<"\t"<<error_column<<endl;
            cout << "ERROR (unexpected token) : ')' expected when token at Line " << target_line;
            cout << " Column " << target_column << " is >>" << gtoken[k].token << "<<" << endl;
        } else if (i != k && (gtoken[k - 1].type == "SYMBOL" || gtoken[k - 1].type == "INT" ||
                              gtoken[k - 1].type == "FLOAT" || gtoken[k - 1].type == "STRING" ||
                              gtoken[k - 1].type == "NIL" || gtoken[k - 1].type == "T")) {  // atom
            // cout <<gtoken[k-1].type<<endl;
            // cout << start_line<<"\t"<<start_column<<endl;
            // cout << error_line<<"\t"<<error_column<<endl;
            cout << "ERROR (unexpected token) : ')' expected when token at Line " << target_line;
            cout << " Column " << target_column << " is >>" << gtoken[k].token << "<<" << endl;
        } else {
            cout << "ERROR (unexpected token) : atom or '(' expected when token at Line " << target_line;
            cout << " Column " << target_column << " is >>" << gtoken[k].token << "<<" << endl;
        }
    } else if (gtoken[k].type.compare("RIGHT-PAREN") == 0) {  // error sexp
        cout << "ERROR (unexpected token) : atom or '(' expected when token at Line " << target_line;
        cout << " Column " << target_column << " is >>" << gtoken[k].token << "<<" << endl;
    } else if (gtoken[k].type == "SYMBOL" || gtoken[k].type == "INT" ||
               gtoken[k].type == "FLOAT" || gtoken[k].type == "STRING" ||
               gtoken[k].type == "NIL" || gtoken[k].type == "T" || gtoken[k].type == "LEFT-PAREN") {  // error )
        cout << "ERROR (unexpected token) : ')' expected when token at Line " << target_line;
        cout << " Column " << target_column << " is >>" << gtoken[k].token << "<<" << endl;
    }

    while (gtoken[k].totalline == gtoken[k + 1].totalline) {
        same_line_token = same_line_token + 1;
        k++;
    }
    return same_line_token;
}
// ----------------------------PL1-----------------------------------