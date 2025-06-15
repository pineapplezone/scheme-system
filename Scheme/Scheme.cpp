# include <iostream>
# include <string>
# include <sstream>
# include <vector>
# include <map>
# include <iomanip>

using namespace std;

# define NOT !

enum TokenType {
	INT, FLOAT, STRING, DOT, LEFT_PAREN, RIGHT_PAREN,
	QUOTE, NIL, SYMBOL, EMPTY, EXIT, T, HASHTAG, OPERATOR
};

struct Token {
	string str;
	TokenType type = EMPTY;
	int line = 1;
	int column = 1;
};

enum NodeType { ATOM, LIST };

struct TreeNode {
	NodeType type = ATOM;
	string val;
	TreeNode* car = nullptr;
	TreeNode* cdr = nullptr;

	TreeNode(NodeType t = ATOM, string v = "", TreeNode* l = nullptr, TreeNode* r = nullptr)
		: type(t), val(v), car(l), cdr(r) {
	}

	TreeNode(const std::string& v) {
		val = v;
		type = ATOM;
		car = nullptr;
		cdr = nullptr;
	}
};

map<string, TreeNode*> environment;
bool quote_exit = false; // 加在main好麻煩, 還要動我的Eval(), 偷懶放全域算了

string ReadLine() {
	string str;
	getline(cin, str);
	return str;
} // ReadLine() 

void Pretty_print(TreeNode* root, int& line, int& column, int indent = 0, bool isTopLevel = true) {

	if (!quote_exit && isTopLevel && root != nullptr && root->type == LIST &&
		root->car != nullptr && root->car->type == ATOM && root->car->val == "exit" &&
		root->cdr != nullptr && root->cdr->type == ATOM && root->cdr->val == "nil") {
		cout << "> \n";
		cout << "Thanks for using OurScheme!" << endl;
		exit(0);
	} // if()


	string indent_str(indent * 2, ' ');        // 2 spaces * indent
	string next_indent_str((indent + 1) * 2, ' ');

	if (root == nullptr) return;

	if (isTopLevel) {
		cout << "> ";
	}

	if (root->type == ATOM) {
		cout << root->val;
		line = 1, column = 1;
		return;
	}

	// 是 LIST
	cout << "( ";
	TreeNode* current = root;
	bool first = true;

	while (current != nullptr) {
		if (current->type == LIST) {
			if (!first) cout << endl << next_indent_str;
			Pretty_print(current->car, line, column, indent + 1, false);
			current = current->cdr;
			first = false;
		}
		else if (current->type == ATOM && current->val == "nil") {
			// 正常結尾 (current是nil) -> 不要印 . nil，直接結束
			break;
		}
		else {
			// improper list
			cout << endl << next_indent_str << ".";
			cout << endl << next_indent_str;
			Pretty_print(current, line, column, indent + 1, false);
			break;
		}
	}

	cout << endl << indent_str << ")";
	line = 1, column = 1;
} // Pretty_print()

class Lexer {
private:
	string source_code;
	int index; // 表示這個source_code的第幾個字元 從1~n
	char currentChar;

	/*
	==================================================================================
	以下這些是提供給GetToken用的函式:
	==================================================================================
	*/

	// 拿這行當前char的下一個char
	void NextChar() {
		currentChar = source_code[index++];
	} // NextChar()

	// 判斷是不是空白字元
	bool IsWhiteSpace(char ch) {
		if (ch == ' ' || ch == '\n' || ch == '\t' || ch == '\0') return true;
		else return false;
	} // bool IsWhiteSpace(char ch)


public:
	Lexer(string str) {
		this->source_code = str;
		index = 0;
		NextChar();
	} // Construct

	// GetToken() 會 return一個token
	Token GetToken(bool& isPrint, int& line, int& column, int& count, bool& close_quote) {
		Token token;
		close_quote = false;

		// Skip white space
		while (IsWhiteSpace(currentChar) && index <= source_code.size()) {
			if (index == source_code.size() && IsWhiteSpace(currentChar)) {
				token.str = "";
				return token;
			} // if()
			NextChar();
			column++;
			count = index;
		} // while()

		int token_start_column = column;  // 新增：紀錄這個 token 的起始 column

		// ;分號的
		if (currentChar == ';') {
			// 是 ';' 代表整行不要
			token.str += currentChar;
			NextChar();
			count = index;
			column++;
			while (index <= source_code.size()) {
				token.str += currentChar;
				NextChar();
				count = index;
				column++;
			}
			return token;
		} // if()

		isPrint = false;

		if (currentChar == '\'') {
			token.str += currentChar;
			NextChar();
			count = index;
			column++;
			return token;
		}

		// ""雙引號的
		else if (currentChar == '\"') {
			token.str += currentChar; // 先存開始的 "
			NextChar();
			count = index;
			column++;


			while (index <= source_code.size()) {
				if (currentChar == '\\') {
					// 讀下一個字元看是否需要轉譯
					NextChar();
					count = index;
					column++;

					if (currentChar == 'n') token.str += '\n';     // 換成真正的換行字元

					else if (currentChar == 't') token.str += '\t';     // 換成真正的 tab

					else if (currentChar == '\"') token.str += '\"';     // 換成真正的 "

					else if (currentChar == '\\') token.str += '\\';     // 換成一個 '\'

					else token.str = token.str + '\\' + currentChar; // 如果不是認得的 escape，就直接保留

				} // if()

				else {
					token.str += currentChar;
					if (currentChar == '"') {
						NextChar();
						count = index;
						column++;
						close_quote = true;
						break;
					} // if()
				} // else()

				NextChar();
				count = index;
				column++;

			} // while()

			return token;
		} // else if()

		// 遇到 '('  or ')' 
		else if (currentChar == '(' || currentChar == ')') {
			token.str += currentChar;
			NextChar();
			count = index;
			column++;
			token.line = line;
			token.column = token_start_column;
			return token;
		} // else if()

		else {

			while (NOT IsWhiteSpace(currentChar) && index <= source_code.size()) {

				if (currentChar == '(' || currentChar == ')' || currentChar == '\"' || currentChar == ';' || currentChar == '\'') break;

				token.str += currentChar;
				NextChar();
				count = index;
				column++;

			} // while()
		} // else()

		token.line = line;
		token.column = token_start_column;
		return token;
	} // GetToken()

	// 每處理完一行 讀新的要初始化
	void Reset(string input) {
		source_code = input;
		index = 0;
		NextChar();
	} // Reset()

	// 拿這整行input的長度大小是多少
	int GetSourceCodeSize() {
		return source_code.size();
	} // GetSourceCodeSize()

};

class Parser {
private:
	Token myToken;
	Token mPeekToken;
	vector<Token> token_list;
	Lexer* myLexer;  // 使用指標，以便從 main() 傳遞 Lexer 物件

	/*
	==================================================================================
	下面是有關Parser的函式:
	==================================================================================
	*/

	// 看這個token是哪一種類型, 決定呼叫哪個方法創node
	TreeNode* Parse_s_exp(bool& isPrint, bool& has_error, int& line, int& column, int& count, int& level, bool& exit) {

		if (IsAtom(myToken)) {
			return Parse_atom();
		} // else if()

		else if (myToken.type == LEFT_PAREN) {
			return Parse_list(isPrint, has_error, line, column, count, level, exit);
		} // else if()

		else if (myToken.type == QUOTE) {
			return Parse_quote(isPrint, has_error, line, column, count, level, exit);
		} // else of()

		return nullptr;

	} // TreeNode * Parse_s_exp()

	TreeNode* Parse_atom() {
		TreeNode* node = new TreeNode();
		node->type = ATOM;
		if (IsNumForm(myToken.str)) ProcessNum(myToken.str);
		node->val = myToken.str;
		return node;
	} // Parse_atom()

	TreeNode* Parse_list(bool& isPrint, bool& has_error, int& line, int& column, int& count, int& level, bool& exit) {
		TreeNode* head = nullptr;
		TreeNode* tail = nullptr;

		while (true) {

			Token last_token = myToken;

			if (!GetNextValidToken(isPrint, has_error, line, column, count, exit)) {
				return nullptr;
			} // if()

			if (has_error || exit) // ⬅️ 新增：如果剛剛GetNextValidToken出錯，就直接丟掉
				return nullptr;

			if (last_token.str == "(" && myToken.str == ".") {
				// 左括號後緊接dot是錯的 (.
				cout << "> ERROR (unexpected token) : atom or '(' expected when token at Line ";
				cout << line << " Column " << myToken.column << " is >>.<<\n\n";
				isPrint = true;
				has_error = true;
				count = myLexer->GetSourceCodeSize() + 1;
				return nullptr;
			} // if()

			if (myToken.type == RIGHT_PAREN) {
				break;
			} // else if()

			else if (myToken.type == DOT) {
				// 處理 improper list (a b . c)
				if (!GetNextValidToken(isPrint, has_error, line, column, count, exit)) {
					// 這邊是.後面沒東西會return error message
					return nullptr;
				} // if()

				if (has_error || exit) // ⬅️ 新增：如果剛剛GetNextValidToken出錯，就直接丟掉
					return nullptr;

				if (myToken.type == RIGHT_PAREN) {
					// dot後面直接遇到右括號是錯的 .)
					cout << "> ERROR (unexpected token) : atom or '(' expected when token at Line ";
					cout << line << " Column " << myToken.column << " is >>)<<\n\n";
					isPrint = true;
					has_error = true;
					count = myLexer->GetSourceCodeSize() + 1;
					return nullptr;
				} // if()

				TreeNode* cdr_node = Parse_s_exp(isPrint, has_error, line, column, count, level, exit);
				if (has_error || exit || cdr_node == nullptr) {
					line--;
					return nullptr;
				} // if()


				// 接下來必須要是 )
				if (!GetNextValidToken(isPrint, has_error, line, column, count, exit)) {
					return nullptr;
				} // if()


				if (myToken.type != RIGHT_PAREN) {
					cout << "> ERROR (unexpected token) : ')' expected when token at Line ";
					//if (myToken.str == ".") line--;
					cout << line << " Column " << --column << " is >>" << myToken.str << "<<\n\n";
					has_error = true, isPrint = true;
					count = myLexer->GetSourceCodeSize() + 1; // 讓Parse()知道這行結束了
					return nullptr;  // 直接放棄這個list
				} // if()

				// 將最後一個尾巴設為 cdr_node
				if (tail != nullptr) {
					tail->cdr = cdr_node;
					return head;
				} // if()
				else {
					// 只有一個 . c 的情況
					return cdr_node;
				} // else()
			} // else if()

			// 如果不是右括號或 DOT，就遞迴呼叫 Parse_s_exp()
			TreeNode* element = Parse_s_exp(isPrint, has_error, line, column, count, level, exit);

			if (has_error || exit || element == nullptr) { // ⬅️ 新增：Parse_s_exp 出錯馬上回
				return nullptr;
			} // if()

			// 做 cons 結構
			TreeNode* new_node = new TreeNode(LIST, "", element, nullptr);
			if (head == nullptr) {
				head = tail = new_node;
			} // if()
			else {
				tail->cdr = new_node;
				tail = new_node;
			} // else()
		} // while()

		// 若沒有 improper list，就以 nil 結尾
		if (head != nullptr) tail->cdr = new TreeNode(ATOM, "nil", nullptr, nullptr);

		else head = new TreeNode(ATOM, "nil", nullptr, nullptr);

		return head;
	} // Parse_list()

	TreeNode* Parse_quote(bool& isPrint, bool& has_error, int& line, int& column, int& count, int& level, bool& exit) {
		// 建立一個新的 LIST 節點
		TreeNode* quote_node = new TreeNode(LIST, "", nullptr, nullptr);

		// 建立一個 ATOM node "quote"
		TreeNode* quote_symbol = new TreeNode(ATOM, "quote", nullptr, nullptr);

		// 第一個子節點是 "quote" 本身
		quote_node->car = quote_symbol;

		// 取得下一個合法的 token
		if (!GetNextValidToken(isPrint, has_error, line, column, count, exit)) {
			delete quote_node;
			delete quote_symbol;
			return nullptr;
		} // if()

		// 解析 quote 後面那個 s-exp
		TreeNode* quoted_exp = Parse_s_exp(isPrint, has_error, line, column, count, level, exit);

		if (quoted_exp == nullptr) {
			delete quote_node;
			delete quote_symbol;
			return nullptr;
		} // if()

		// quote 的 cdr 是一個 LIST，包含那個被 quote 的東西，且結尾是 nil
		TreeNode* inner_list = new TreeNode(LIST, "", quoted_exp, new TreeNode(ATOM, "nil", nullptr, nullptr));
		quote_node->cdr = inner_list;

		return quote_node;
	} // Parse_quote()


	/*
	==================================================================================
	 區隔一下: 下面是給這些內部函式用的輔助函式
	==================================================================================
	*/

	// 定義token的type
	void Decide_token_type() {

		if (myToken.str == "") myToken.type = EMPTY;

		else if (myToken.str == "(") myToken.type = LEFT_PAREN;

		else if (myToken.str == ")") myToken.type = RIGHT_PAREN;

		else if (IsNumForm(myToken.str)) {
			for (int i = 0; i < myToken.str.size(); i++) {
				if (myToken.str[i] == '.') {
					// 是float
					myToken.type = FLOAT;
					break;
				} // if()
			} // for()

			if (myToken.type == EMPTY) myToken.type = INT;
		} // else if()

		else if (myToken.str == ".") myToken.type = DOT;


		else if (myToken.str == "\'") myToken.type = QUOTE;

		else { // others
			if (myToken.str == "#f") {
				myToken.str = "nil";
				myToken.type = NIL;
			} // if()

			else if (myToken.str == "t" || myToken.str == "#t") {
				myToken.str = "#t";
				myToken.type = T;
			} // else if

			else myToken.type = SYMBOL;
		} // else()

	} // Decide_token_type()

	// 看是不是ATOM
	bool IsAtom(Token token) {
		if (myToken.type == INT || myToken.type == FLOAT || myToken.type == SYMBOL ||
			myToken.type == STRING || myToken.type == T || myToken.type == NIL) {
			return true;
		}  // if()
		else return false;
	} // IsAtom()

	// 一定會拿到一個有效 token，不會拿到 EMPTY
	bool GetNextValidToken(bool& isPrint, bool& has_error, int& line, int& column, int& count, bool& exit) {
		bool close_quote = false;
		while (true) {
			myToken = myLexer->GetToken(isPrint, line, column, count, close_quote);
			Decide_token_type();

			if ((myToken.str[0] == '\"' && myToken.str[myToken.str.size() - 1] != '\"') || (myToken.str == "\"") ||
				(!close_quote && (myToken.str[0] == '\"' && myToken.str[myToken.str.size() - 1] == '\"'))) {
				/* 這邊是有error message， 有印 然後這行等於解析完了 */
				cout << "> ERROR (no closing quote) : END-OF-LINE encountered at Line ";
				cout << line << " Column " << column << "\n\n";
				line = 1;
				isPrint = true;
				count = myLexer->GetSourceCodeSize() + 1;
				has_error = true;
				return false;
			} // else if()

			if (myToken.str != "" && myToken.str[0] != ';') return true; // 成功拿到一個有效token
			// 如果這行沒token了，要讀下一行
			string input = ReadLine();

			// 682~684 原本在˙691
			myLexer->Reset(input);
			line++;
			column = 1;

			if (input == "" && cin.eof()) {
				cout << "> ERROR (no more input) : END-OF-FILE encountered";
				exit = true, has_error = true;
				return false;
			}  // if()

		} // while()
	} // GetNextValidToken()

	// 是不是數字的形式
	bool IsNumForm(string str) {
		bool hasInteger = false;
		int count_dot = 0; // 如果超過一個點, 就不是數字
		for (int i = 0; i < str.size(); i++) {
			if (str[i] != '+' && str[i] != '-' &&
				str[i] != '.' && (str[i] < '0' || str[i] > '9')) {
				return false;
			} // if()

			if (str[i] >= '0' && str[i] <= '9') hasInteger = true;
			if (str[i] == '.') count_dot++;
		} // for()

		// 超過一個dot
		if (count_dot > 1) return false;

		// 只有符號，沒有數字
		if (NOT hasInteger) return false;

		return true;
	} // IsNumForm()

	// 完整數字的格式: 補零、四捨五入...
	void ProcessNum(string& num) {
		size_t dotPos = num.find('.'); // 找到小數點位置

		if (dotPos == std::string::npos) { // 沒有小數點
			if (num[0] == '+' && num[1] != '+') num.erase(0, 1); // 如果前面是'+'要刪掉
			return;
		} // if()

		/* 以下是有小數點的部分 */

		// 如果開頭是+ 且不是+-， 刪掉開頭的'+'
		if (num[0] == '+' && num[1] != '-') num.erase(0, 1);


		// 如果字串開頭是 '.'，加 '0'
		if (num[0] == '.') num = "0" + num;

		// 如果開頭是 + 或 -，但後面緊接著 '.'，則加 '0'
		else if ((num[0] == '+' || num[0] == '-') && num[1] == '.') {
			num.insert(1, "0");  // 在 '+' 或 '-' 之後加 '0'
		} // else if()
		// 如果前面是+-
		else if ((num[0] == '+' && num[1] == '-') && num[2] == '.') {
			num.insert(2, "0");  // 在 '+-' 之後加 '0'
		} // else if()

		// 重新計算小數點位置
		dotPos = num.find('.');

		// 計算小數點後的位數
		size_t decimalPlaces = num.size() - dotPos - 1;

		/*以下為處理小數點要至後三位 注意: 若開頭為+-就不要動*/

		if (num[0] == '+' && num[1] == '-') return;

		if (decimalPlaces < 3) {
			// 不足 3 位，補 0
			num.append(3 - decimalPlaces, '0');
		} // if()
		// 如果超過3位要四捨五入
		else if (decimalPlaces > 3) {
			char roundDigit = num[dotPos + 4];  // 第 4 位數
			num = num.substr(0, dotPos + 4);    // 先截取前 3 位
			if (roundDigit >= '5') {  // 需要進位
				for (int i = dotPos + 3; i >= 0; i--) {
					if (num[i] == '.') continue;  // 跳過小數點

					if (num[i] == '9') {
						num[i] = '0';  // 9 遇到進位變 0，繼續往前傳遞
					} // if()
					else {
						num[i]++;  // 其他數字 +1 後結束
						break;
					} // else()
				} // for()

				// 如果進位到最前面，補 '1'，例如 9.999 → 10.000 、 8.999
				bool allZeroDot = true;
				for (int k = 0; k < num.size(); k++) {
					if (num[k] != '0' && num[k] != '.') {
						allZeroDot = false;
					} // if()
				} // for

				if (allZeroDot) {
					num.insert(0, "1");
				} // if()
			} // if()
		} // if()
	} // CheckAndProcessNum()


public:
	Parser(Lexer* lexer) {
		myLexer = lexer;
	} // Constructor()

	// 解析輸入，直到遇到 (exit) 或 EOF, 會把exit設成true, main就會停止
	TreeNode* Parse(bool& isPrint, bool& has_error, int& line, int& column, int& count, int& level, bool& exit) {
		bool close_quote = false;
		if (count > myLexer->GetSourceCodeSize()) {

			string input = ReadLine();
			myLexer->Reset(input);
			line++;
			if (isPrint) {
				line = 1;
				isPrint = false;
			} // if()
			column = 1;
			has_error = false;
			if (input == "" && cin.eof()) {
				cout << "> ERROR (no more input) : END-OF-FILE encountered";
				exit = true;
			} // if()
		} // if()

		TreeNode* root = nullptr;
		myToken = myLexer->GetToken(isPrint, line, column, count, close_quote);
		Decide_token_type();

		if (myToken.str[0] == ';' || myToken.str == "") {
			count = myLexer->GetSourceCodeSize() + 1;
			has_error = true;
		} // if

		else if ((myToken.str[0] == '\"' && myToken.str[myToken.str.size() - 1] != '\"') || myToken.str == "\"" ||
			(!close_quote && (myToken.str[0] == '\"' && myToken.str[myToken.str.size() - 1] == '\"'))) {
			cout << "> ERROR (no closing quote) : END-OF-LINE encountered at Line " << line << " Column " << column << "\n\n";
			isPrint = true, has_error = true;
			line = 1, column = 1;
			count = myLexer->GetSourceCodeSize() + 1;
		} // else if()

		else if (myToken.str == ")") {
			cout << "> ERROR (unexpected token) : atom or '(' expected when token at Line " << myToken.line << " Column " << myToken.column << " is >>)<<\n\n";
			isPrint = true, has_error = true;
			line = 1, column = 1;
			count = myLexer->GetSourceCodeSize() + 1;
		} // else if()

		else if (myToken.str == "(") {
			root = Parse_list(isPrint, has_error, line, column, count, level, exit);
		}
		else if (myToken.str == "\'") {
			root = Parse_s_exp(isPrint, has_error, line, column, count, level, exit);
		}
		else {
			if (myToken.str == "t") myToken.str = "#t";
			else if (myToken.str == "()" || myToken.str == "#f") myToken.str = "nil";
			else if (myToken.str == ".") {
				cout << "> ERROR (unexpected token) : atom or '(' expected when token at Line "
					<< line << " Column " << myToken.column << " is >>.<<\n\n";
				isPrint = true, has_error = true;
				line = 1, column = 1;
				count = myLexer->GetSourceCodeSize() + 1;
			} // else if()
			else if (IsNumForm(myToken.str)) ProcessNum(myToken.str);

			if (NOT isPrint && NOT has_error) {
				root = Parse_s_exp(isPrint, has_error, line, column, count, level, exit);
			} // if()
		} // else()

		if (exit) return nullptr;

		return root;
	} // Parse()

};

class Evaluator {

private:
	map<string, TreeNode*> m_env;
	map<string, TreeNode*> temp_env;

	bool clear_env = false;
	bool eval_error = false;

	TreeNode* original_root = nullptr;

	/*
	==================================================================================
	下面是有關Evaluator的函式:
	==================================================================================
	*/

	// Project 2-1: take out the require part
	TreeNode* Eval_quote(TreeNode* expr) {
		quote_exit = true;
		// (quote x) 結構：expr->car = quote, expr->cdr->car = x
		if (!expr->cdr || !expr->cdr->car) {
			cout << "ERROR: quote expects 1 argument." << endl;
			eval_error = true;
			return nullptr;
		}
		return expr->cdr->car;  // 不求值，直接返回引號後的表達式
	}

	TreeNode* Eval_cons(TreeNode* expr) {
		// (cons 3 4)

		int element_count = 0;

		// Just: (cons) or (cons 3)  cons後面不足兩個東東, 或超過三個 (cons 1 2)
		if (!expr->cdr || expr->cdr->val == "nil" || expr->cdr->cdr->val == "nil" || expr->cdr->cdr->cdr->val != "nil") {
			HandleCaculateError(element_count, expr->car->val, "not enough args");
			eval_error = true;
			return nullptr;
		} // if()

		// legal form
		else {
			// 取參數一與參數二
			TreeNode* arg1 = expr->cdr->car;
			TreeNode* arg2 = expr->cdr->cdr->car;

			// 對兩個參數進行求值
			TreeNode* eval1 = Eval(arg1);
			if (eval_error) return nullptr;
			if (clear_env) {
				m_env = temp_env;
				cout << "> ERROR (level of CLEAN-ENVIRONMENT)";
				eval_error = true;
				clear_env = false;
				return nullptr;
			}

			TreeNode* eval2 = Eval(arg2);
			if (eval_error) return nullptr;
			// 建立新 cons cell，eval1 為 car，eval2 為 cdr
			TreeNode* result = new TreeNode();
			result->type = LIST; // 如果你有這個欄位
			result->car = eval1;
			result->cdr = eval2;
			return result;
		} // else()
	} // Eval_cons()

	TreeNode* Eval_define(TreeNode* expr) {
		// Just: (define) or (define 3)  cons後面不足兩個東東, 或超過三個
		if (!expr->cdr || expr->cdr->val == "nil" || expr->cdr->cdr->val == "nil" || expr->cdr->cdr->cdr->val != "nil") {
			cout << "> ERROR (DEFINE format) : ";
			int a = 0;
			Pretty_print(expr, a, a, 0, false);
			eval_error = true;
			return nullptr;
		} // if()

		else if (!IsTopLevel(expr) && !eval_error) {
			cout << "> ERROR (level of DEFINE)";
			eval_error = true;
			return nullptr;
		} // else if()

		// legal form
		else if (!eval_error) {
			TreeNode* val_node = expr->cdr->cdr->car;
			TreeNode* value = Eval(val_node);

			if (!eval_error) {

				if (!IsVariableName(expr->cdr->car->val) || IsSyntaxForm(expr->cdr->car->val)) {
					cout << "> ERROR (DEFINE format) : ";
					int a = 0;
					Pretty_print(expr, a, a, 0, false);
					eval_error = true;
					return nullptr;
				}

				m_env[expr->cdr->car->val] = value;
				cout << "> " << expr->cdr->car->val << " defined";
			}

			return nullptr;
		} // else()

		return nullptr;
	} // Eval_define()

	TreeNode* Look_up(TreeNode* atom) {
		std::string variable_name = atom->val;
		auto it = m_env.find(variable_name);

		if (it != m_env.end()) {
			/*  map<std::string, TreeNode*> environment;
				map 的 key 是變數名稱 (string)
				對應的 value 是指向對應值（或資料）的 TreeNode* 指標
				而it->second就是此變數對應的TreeNode*
			*/
			return it->second;
		} // if()

		else {

			if (IsSyntaxForm(variable_name)) {
				string procedure = "#<procedure " + variable_name + ">";
				return new TreeNode(ATOM, procedure);
			} // if()

			else if (variable_name == "clean-environment" || variable_name == "exit") {
				return nullptr;
			} // else if()

			else {
				cout << "> ERROR (unbound symbol) : " << variable_name;
				eval_error = true;
				return nullptr;
			} // else

		} // else()
	} // Look_up()

	TreeNode* Eval_list(TreeNode* expr) {
		TreeNode* args = expr->cdr;  // 取出 (list ...) 的參數部分
		TreeNode* head = nullptr;    // 回傳的 list 開頭
		TreeNode* tail = nullptr;    // 為了接在 list 後面

		while (args != nullptr && args->car != nullptr) {
			// 對每個引數求值
			TreeNode* evaluated = Eval(args->car);
			if (eval_error) return nullptr;
			// 建立一個新的節點包住這個值
			TreeNode* newNode = new TreeNode(LIST, "", evaluated, nullptr);

			// 接上去 list
			if (head == nullptr) {
				head = newNode;
				tail = newNode;
			}
			else {
				tail->cdr = newNode;
				tail = newNode;
			}

			// 移動到下一個參數
			args = args->cdr;
		}

		if (args->type == ATOM && args->val != "nil") {
			cout << "> ERROR (non-list) : ";
			eval_error = true;
			int a = 0;
			Pretty_print(expr, a, a, 0, false);
			return nullptr;
		}

		if (head == nullptr) return new TreeNode(ATOM, "nil", nullptr, nullptr);
		else return head;
	} // Eval_list()

	TreeNode* Eval_car(TreeNode* expr) {

		// 確保car後只帶一個參數
		// expr->cdr->cdr->val == "nil" 代表他只有一個參數
		// 所以!=就是他超過一個參數了, 而cdr跟car都只能帶一個參數
		if (!expr->cdr || expr->cdr->cdr->val != "nil") {
			cout << "> ERROR (incorrect number of arguments) : car";
			eval_error = true;
			return nullptr;
		}

		TreeNode* arg = expr->cdr->car;
		TreeNode* eval_arg = Eval(arg);
		if (eval_error) return nullptr;
		if (!eval_arg || !eval_arg->car) {
			if (eval_arg) {
				HandleCaculateError(9, expr->car->val, eval_arg->val);
				int a = 0;
				Pretty_print(eval_arg, a, a, 0, false);
			}
			eval_error = true;
			return nullptr;
		}

		return eval_arg->car;
	}

	TreeNode* Eval_cdr(TreeNode* expr) {

		// 確保cdr後只帶一個參數
		// expr->cdr->cdr->val == "nil" 代表他只有一個參數
		// 所以!=就是他超過一個參數了, 而cdr跟car都只能帶一個參數
		if (!expr->cdr || expr->cdr->cdr->val != "nil") {
			cout << "> ERROR (incorrect number of arguments) : cdr";
			eval_error = true;
			return nullptr;
		}

		TreeNode* arg = expr->cdr->car;
		TreeNode* eval_arg = Eval(arg);
		if (eval_error) return nullptr;
		if (!eval_arg || !eval_arg->car) {
			if (eval_arg) {
				HandleCaculateError(9, expr->car->val, eval_arg->val);
				int a = 0;
				Pretty_print(eval_arg, a, a, 0, false);
			}
			eval_error = true;
			return nullptr;
		}

		return eval_arg->cdr;
	}

	TreeNode* Eval_clean_environment(TreeNode* expr) {
		clear_env = true;
		temp_env = m_env;
		return Reset_env();
	} // Eval_clear_environment()

	TreeNode* Reset_env() {
		m_env.clear();
		return new TreeNode(ATOM, "environment cleaned", nullptr, nullptr);
	} // Reset_env()

	// ---------------------------------------------------------------------------------

	// Project 2-2:  compare is the require form or not && +-*/><.....
	TreeNode* Eval_pair(TreeNode* expr) {
		// 檢查參數數量是否為 1 (pairs? 1) ::只能有一個參數
		if (!expr->cdr || expr->cdr->val == "nil" || expr->cdr->cdr->val != "nil") {
			HandleCaculateError(0, expr->car->val, "not enough args");
			return nullptr;
		}

		// 對參數進行求值
		TreeNode* arg = expr->cdr->car;
		TreeNode* evaluated = Eval(arg);

		if (eval_error) return nullptr;

		// 如果有 car 或 cdr 就算是 pair（包含 dotted pair 與 list）
		if (evaluated != nullptr && (evaluated->car != nullptr || evaluated->cdr != nullptr)) {
			return new TreeNode(ATOM, "#t", nullptr, nullptr);
		}
		else {
			return new TreeNode(ATOM, "nil", nullptr, nullptr);
		}
	}

	TreeNode* Eval_null(TreeNode* expr) {

		if (!expr->cdr || expr->cdr->val == "nil" || expr->cdr->cdr->val != "nil") {
			HandleCaculateError(0, expr->car->val, "not enough args");
			return nullptr;
		}

		TreeNode* arg = Eval(expr->cdr->car);
		if (eval_error) return nullptr;

		if (arg == nullptr || (arg->type == ATOM && arg->val == "nil")) {
			return new TreeNode(ATOM, "#t", nullptr, nullptr);
		}
		else {
			return new TreeNode(ATOM, "nil", nullptr, nullptr);
		}
	}

	TreeNode* Eval_integer(TreeNode* expr) {
		if (!expr->cdr || expr->cdr->val == "nil" || expr->cdr->cdr->val != "nil") {
			HandleCaculateError(0, expr->car->val, "not enough args");
			return nullptr;
		}

		TreeNode* arg = Eval(expr->cdr->car);
		if (eval_error) return nullptr;

		if (arg->type == ATOM) {
			string val = arg->val;

			if (!IsNumForm(val)) return new TreeNode(ATOM, "nil", nullptr, nullptr);

			for (const auto& i : val) {
				if (i == '.') return new TreeNode(ATOM, "nil", nullptr, nullptr);
			} // for()

			return new TreeNode(ATOM, "#t", nullptr, nullptr);

		} // if()

	} // Eval_integer()

	TreeNode* Eval_real(TreeNode* expr) {
		if (!expr->cdr || expr->cdr->val == "nil" || expr->cdr->cdr->val != "nil") {
			HandleCaculateError(0, expr->car->val, "not enough args");
			return nullptr;
		}

		TreeNode* arg = Eval(expr->cdr->car);
		if (eval_error) return nullptr;

		if (arg->type == ATOM) {
			string val = arg->val;

			if (!IsNumForm(val)) return new TreeNode(ATOM, "nil", nullptr, nullptr);

			else return new TreeNode(ATOM, "#t", nullptr, nullptr);

		} // if()
	} // Eval_real()

	TreeNode* Eval_number(TreeNode* expr) {
		if (!expr->cdr || expr->cdr->val == "nil" || expr->cdr->cdr->val != "nil") {
			HandleCaculateError(0, expr->car->val, "not enough args");
			return nullptr;
		}

		TreeNode* arg = Eval(expr->cdr->car);
		if (eval_error) return nullptr;

		if (arg->type == ATOM) {
			string val = arg->val;

			if (!IsNumForm(val)) return new TreeNode(ATOM, "nil", nullptr, nullptr);

			else return new TreeNode(ATOM, "#t", nullptr, nullptr);

		} // if()
	}

	TreeNode* Eval_string(TreeNode* expr) {
		if (!expr->cdr || expr->cdr->val == "nil" || expr->cdr->cdr->val != "nil") {
			HandleCaculateError(0, expr->car->val, "not enough args");
			return nullptr;
		}

		TreeNode* arg = Eval(expr->cdr->car);
		if (eval_error) return nullptr;

		if (arg->type == ATOM) {
			string val = arg->val;

			if (!IsStringForm(val)) return new TreeNode(ATOM, "nil", nullptr, nullptr);

			else return new TreeNode(ATOM, "#t", nullptr, nullptr);

		} // if()
	} // Eval_string()

	TreeNode* Eval_boolean(TreeNode* expr) {
		if (!expr->cdr || expr->cdr->val == "nil" || expr->cdr->cdr->val != "nil") {
			HandleCaculateError(0, expr->car->val, "not enough args");
			return nullptr;
		}

		TreeNode* arg = Eval(expr->cdr->car);
		if (eval_error) return nullptr;

		if (arg->type == ATOM && (arg->val == "#t" || arg->val == "nil")) {
			return new TreeNode(ATOM, "#t");
		}
		else {
			return new TreeNode(ATOM, "nil");
		}
	} // Eval_boolean()

	TreeNode* Eval_symbol(TreeNode* expr) {

		if (!expr->cdr || expr->cdr->val == "nil" || expr->cdr->cdr->val != "nil") {
			HandleCaculateError(0, expr->car->val, "not enough args");
			return nullptr;
		}

		TreeNode* arg = Eval(expr->cdr->car);
		if (eval_error) return nullptr;

		if (arg->type == ATOM && IsVariableName(arg->val)) {
			return new TreeNode(ATOM, "#t");
		}
		else {
			return new TreeNode(ATOM, "nil");
		}
	} // Eval_symbol()

	/* 針對下面這些計算跟比較, 如果arguments足夠兩個(含以上),
	   但是這裡面可能第一個或第二個不是數字, 不符合格式, 那輸出的error message要是"格式不合"
	   所以如果有這種錯誤, 我直接把element_count的值給他10, 符合大於2的條件

	   好像也不用, 我直接把Handle()的判斷改成element_count == 0
	   反正我每個計算跟比較一開始都有先看arguments數量夠不夠
	*/

	// + - * /
	TreeNode* Eval_add(TreeNode* expr) {
		int element_count = 0;
		double result = 0;
		bool has_float = false;
		TreeNode* args = expr->cdr;

		// 確定至少要有兩個變數
		if (!expr->cdr || expr->cdr->val == "nil" || expr->cdr->cdr->val == "nil") {
			HandleCaculateError(element_count, expr->car->val, "not enough args");
			eval_error = true;
			return nullptr;
		} // if()

		while (args->val != "nil") {
			TreeNode* evaluated = Eval(args->car);
			++element_count; // 確定有變數, element_count+1

			if (eval_error) return nullptr;

			if (!IsNumForm(evaluated->val)) {
				HandleCaculateError(element_count, expr->car->val, evaluated->val);
				eval_error = true;
				int a = 0;
				Pretty_print(evaluated, a, a, 0, false);
				return nullptr;
			} // if()

			// 如果有過浮點數了, 就算有了, 之後不要再跑這個判斷, 太浪費時間 ( for: !has_float)
			if (!has_float && IsFloat(evaluated->val)) has_float = true;

			result = result + stod(evaluated->val);
			args = args->cdr;

		} // while()

		if (!has_float) return new TreeNode(ATOM, to_string((int)result));
		else return new TreeNode(ATOM, FormatFloatForm(result));
	} // Eval_add()

	TreeNode* Eval_sub(TreeNode* expr) {
		int element_count = 0;
		double result = 0;
		bool has_float = false;
		TreeNode* args = expr->cdr;

		// 確定至少要有兩個變數
		if (!expr->cdr || expr->cdr->val == "nil" || expr->cdr->cdr->val == "nil") {
			HandleCaculateError(element_count, expr->car->val, "not enough args");
			eval_error = true;
			return nullptr;
		} // if()

		while (args->val != "nil") {
			TreeNode* evaluated = Eval(args->car);
			++element_count; // 確定有變數, element_count+1

			if (eval_error) return nullptr;

			if (!IsNumForm(evaluated->val)) {
				HandleCaculateError(element_count, expr->car->val, evaluated->val);
				eval_error = true;
				int a = 0;
				Pretty_print(evaluated, a, a, 0, false);
				return nullptr;
			} // if()

			// 如果有過浮點數了, 就算有了, 之後不要再跑這個判斷, 太浪費時間 ( for: !has_float)
			if (!has_float && IsFloat(evaluated->val)) has_float = true;

			// (- 3 7 10): 第一次算的時候會變成算 0-3, 所以第一次不要計算
			if (element_count < 2) result = stod(evaluated->val);
			else result = result - stod(evaluated->val);
			args = args->cdr;

		} // while()

		if (!has_float) return new TreeNode(ATOM, to_string((int)result));
		else return new TreeNode(ATOM, FormatFloatForm(result));
	}

	TreeNode* Eval_mul(TreeNode* expr) {
		int element_count = 0;
		double result = 1;
		bool has_float = false;
		TreeNode* args = expr->cdr;

		// 確定至少要有兩個變數
		if (!expr->cdr || expr->cdr->val == "nil" || expr->cdr->cdr->val == "nil") {
			HandleCaculateError(element_count, expr->car->val, "not enough args");
			eval_error = true;
			return nullptr;
		} // if()

		while (args->val != "nil") {
			TreeNode* evaluated = Eval(args->car);
			++element_count; // 確定有變數, element_count+1

			if (eval_error) return nullptr;

			if (!IsNumForm(evaluated->val)) {
				HandleCaculateError(element_count, expr->car->val, evaluated->val);
				eval_error = true;
				int a = 0;
				Pretty_print(evaluated, a, a, 0, false);
				return nullptr;
			} // if()


			// 如果有過浮點數了, 就算有了, 之後不要再跑這個判斷, 太浪費時間 ( for: !has_float)
			if (!has_float && IsFloat(evaluated->val)) has_float = true;

			result *= stod(evaluated->val);
			args = args->cdr;
		} // while()

		if (!has_float) return new TreeNode(ATOM, to_string((int)result));
		else return new TreeNode(ATOM, FormatFloatForm(result));
	} // Eval_mul()

	TreeNode* Eval_div(TreeNode* expr) {
		int element_count = 0;
		double result = 1;
		bool has_float = false;
		TreeNode* args = expr->cdr;

		// 確定至少要有兩個變數
		if (!expr->cdr || expr->cdr->val == "nil" || expr->cdr->cdr->val == "nil") {
			HandleCaculateError(element_count, expr->car->val, "not enough args");
			eval_error = true;
			return nullptr;
		} // if()

		while (args->val != "nil") {
			TreeNode* evaluated = Eval(args->car);
			++element_count; // 確定有變數, element_count+1

			if (eval_error) return nullptr;

			if (!IsNumForm(evaluated->val)) {
				HandleCaculateError(element_count, expr->car->val, evaluated->val);
				eval_error = true;
				int a = 0;
				Pretty_print(evaluated, a, a, 0, false);
				return nullptr;
			} // if()

			// 如果有過浮點數了, 就算有了, 之後不要再跑這個判斷, 太浪費時間 ( for: !has_float)
			if (!has_float && IsFloat(evaluated->val)) has_float = true;

			if (element_count < 2) result = stod(evaluated->val);
			else {
				if (stod(evaluated->val) == 0.0) {
					cout << "> ERROR (division by zero) : /";
					eval_error = true;
					return nullptr;
				} // if()
				else result /= stod(evaluated->val);
			} // else()

			args = args->cdr;
		} // while()

		if (!has_float) return new TreeNode(ATOM, to_string((int)result));
		else return new TreeNode(ATOM, FormatFloatForm(result));
	} // Eval_div()

	// not > < >= <= =
	TreeNode* Eval_not(TreeNode* expr) {
		int element_count = 0;
		TreeNode* args = expr->cdr;
		TreeNode* result = expr;

		// 檢查只能有一個參數
		if (!expr->cdr || expr->cdr->val == "nil" || expr->cdr->cdr->val != "nil") {
			HandleCaculateError(0, expr->car->val, "not enough args");
			return nullptr;
		}

		while (args->val != "nil") {
			TreeNode* evaluated = Eval(args->car);
			++element_count; // 確定not後面有東西 element_count+1

			if (eval_error) return nullptr;

			// not 只能有一個參數
			if (element_count > 1) {
				HandleCaculateError(element_count, expr->car->val, evaluated->val);
				eval_error = true;
				return nullptr;
			} // if()

			if (evaluated->val == "nil" || evaluated->val == "0") result = new TreeNode(ATOM, "#t");
			else result = new TreeNode(ATOM, "nil");

			args = args->cdr;

		} // while()

		return result;
	} // Eval_not()

	TreeNode* Eval_number_compare(TreeNode* expr) {
		bool result = true; // 紀錄比較結果是否曾經false
		// 至少要有兩個變數比較, 且只能為數字
		int element_count = 0;
		string op = expr->car->val;
		TreeNode* args = expr->cdr;

		// 確定至少要有兩個變數
		if (!expr->cdr || expr->cdr->val == "nil" || expr->cdr->cdr->val == "nil") {
			HandleCaculateError(element_count, expr->car->val, "not enough args");
			eval_error = true;
			return nullptr;
		} // if()

		// 拿出第一個argument,看是不是數字
		TreeNode* evaluated = Eval(args->car);
		++element_count;
		if (eval_error) return nullptr;

		if (!IsNumForm(evaluated->val)) {
			HandleCaculateError(element_count, expr->car->val, evaluated->val);
			eval_error = true;
			int a = 0;
			Pretty_print(evaluated, a, a, 0, false);
			return nullptr;
		} // if()

		double num1 = stod(evaluated->val);
		args = args->cdr;


		while (args->val != "nil") {
			evaluated = Eval(args->car);
			++element_count; // 確定後面有東西 element_count+1
			if (eval_error) return nullptr;
			// 這邊先看是不是數字
			if (!IsNumForm(evaluated->val)) {
				HandleCaculateError(element_count, expr->car->val, evaluated->val);
				eval_error = true;
				int a = 0;
				Pretty_print(evaluated, a, a, 0, false);
				return nullptr;
			} // if()

			double num2 = stod(evaluated->val);
			if (!NumberComparor(num1, num2, op)) result = false;

			num1 = num2;
			args = args->cdr;

		} // while()

		// 比較結果錯誤不能直接return答案, 要最後才return, 因為要先確認比較的變數是不是都是正確type
		if (!result) return new TreeNode(ATOM, "nil");

		// 比較結果皆正確
		else return new TreeNode(ATOM, "#t");

	} // Eval_number_compare()

	// string append and compare
	TreeNode* Eval_string_append(TreeNode* expr) {
		// 先看有沒有兩個參數, 再看參數是不是string
		int element_count = 0;
		string result_str;
		TreeNode* args = expr->cdr;

		// 確定至少要有兩個變數
		if (!expr->cdr || expr->cdr->val == "nil" || expr->cdr->cdr->val == "nil") {
			HandleCaculateError(element_count, expr->car->val, "not enough args");
			eval_error = true;
			return nullptr;
		} // if()

		while (args->val != "nil") {
			TreeNode* evaluated = Eval(args->car);
			++element_count; // 確定後面有東西 element_count+1

			if (eval_error) return nullptr;

			if (!IsStringForm(evaluated->val)) {
				HandleCaculateError(element_count, expr->car->val, evaluated->val);
				eval_error = true;
				int a = 0;
				Pretty_print(evaluated, a, a, 0, false);
				return nullptr;
			} // if()

			result_str += evaluated->val.substr(1, evaluated->val.size() - 2);

			args = args->cdr;
		} // while()

		result_str = "\"" + result_str + "\"";
		return new TreeNode(ATOM, result_str);
	} // Eval_string_append()

	TreeNode* Eval_string_compare(TreeNode* expr) {
		bool result = true; // 紀錄比較結果是否曾經false

		// 至少要有兩個變數比較
		int element_count = 0;
		string op = expr->car->val;
		TreeNode* args = expr->cdr;

		// 確定至少要有兩個變數
		if (!expr->cdr || expr->cdr->val == "nil" || expr->cdr->cdr->val == "nil") {
			HandleCaculateError(element_count, expr->car->val, "not enough args");
			eval_error = true;
			return nullptr;
		} // if()

		// 拿出第一個argument,看是不是字串
		TreeNode* evaluated = Eval(args->car);
		++element_count;

		if (eval_error) return nullptr;


		if (!IsStringForm(evaluated->val)) {
			HandleCaculateError(element_count, expr->car->val, evaluated->val);
			eval_error = true;
			int a = 0;
			Pretty_print(evaluated, a, a, 0, false);
			return nullptr;
		} // if()

		string str1 = evaluated->val;
		args = args->cdr;

		while (args->val != "nil") {
			evaluated = Eval(args->car);
			++element_count;

			if (eval_error) return nullptr;

			// 這邊先看是不是數字
			if (!IsStringForm(evaluated->val)) {
				HandleCaculateError(element_count, expr->car->val, evaluated->val);
				eval_error = true;
				int a = 0;
				Pretty_print(evaluated, a, a, 0, false);
				return nullptr;
			} // if()

			string str2 = evaluated->val;
			if (!StringComparor(str1, str2, op)) result = false;

			++element_count; // 確定not後面有東西 element_count+1
			str1 = str2;
			args = args->cdr;

		} // while()

		// 比較結果錯誤不能直接return答案, 要最後才return, 因為要先確認比較的變數是不是都是正確type
		if (!result) return new TreeNode(ATOM, "nil");

		// 比較結果皆正確
		else return new TreeNode(ATOM, "#t");
	} // Eval_string_compare()

	TreeNode* Eval_eqv_compare(TreeNode* expr) {
		// 至少要有兩個變數比較
		TreeNode* args = expr->cdr;

		// 確定至少要有兩個變數, 且不能超過兩個  !!就是只能兩個啦!!
		if (!expr->cdr || expr->cdr->val == "nil" || expr->cdr->cdr->val == "nil" || expr->cdr->cdr->cdr->val != "nil") {
			HandleCaculateError(0, expr->car->val, "not enough args");
			eval_error = true;
			return nullptr;
		} // if()

		TreeNode* node1 = Eval(args->car);
		if (eval_error) return nullptr;

		TreeNode* node2 = Eval(args->cdr->car);
		if (eval_error) return nullptr;


		if (!EqvComparor(node1, node2))return new TreeNode(ATOM, "nil");
		else return new TreeNode(ATOM, "#t");

	} // Eval_eqv_compare()

	TreeNode* Eval_equal_compare(TreeNode* expr) {
		// 至少要有兩個變數比較
		TreeNode* args = expr->cdr;

		// 確定至少要有兩個變數, 且不能超過兩個  !!就是只能兩個啦!!
		if (!expr->cdr || expr->cdr->val == "nil" || expr->cdr->cdr->val == "nil" || expr->cdr->cdr->cdr->val != "nil") {
			HandleCaculateError(0, expr->car->val, "not enough args");
			eval_error = true;
			return nullptr;
		} // if()

		TreeNode* node1 = Eval(args->car);
		if (eval_error) return nullptr;

		TreeNode* node2 = Eval(args->cdr->car);
		if (eval_error) return nullptr;

		if (!EqualComparor(node1, node2))return new TreeNode(ATOM, "nil");
		else return new TreeNode(ATOM, "#t");

	} // Eval_equal_compare()

	// ------------------------------------------------------------------------------

	// Project 2-3:  if and condition
	TreeNode* Eval_if(TreeNode* expr) {

		// 至少要有兩個變數比較
		int element_count = 0;
		TreeNode* args = expr->cdr;

		// 確定至少要有兩個變數
		if (!expr->cdr || expr->cdr->val == "nil" || expr->cdr->cdr->val == "nil") {
			HandleCaculateError(element_count, expr->car->val, "not enough args");
			eval_error = true;
			return nullptr;
		} // if()

		// 如果有四個變數就是錯的格式(if #t 5 6 7) (include atom nil)
		if (GetTotalArgs(expr) >= 6) {
			HandleCaculateError(element_count, expr->car->val, "not enough args");
			eval_error = true;
			return nullptr;
		} // if()

		// 至少要有兩個參數, 如果test結果為nil, 則要有三個參數, 超過三個皆為錯
		// 拿出前兩個參數
		TreeNode* test_args = args->car;
		TreeNode* args2 = args->cdr->car;
		element_count = 2; // 已有兩個參數

		TreeNode* test_result = Eval(test_args);
		if (eval_error) return nullptr;

		if (test_result->val == "nil") {
			// 如果test計算出來是false, 那就要找第三個參數, 如果第三個參數不存在, 就是error
			if (args->cdr->cdr->val == "nil") {
				// 代表第三個參數不存在
				HandleCaculateError(-1, expr->car->val, "not enough args");
				eval_error = true;
				int a = 0;
				Pretty_print(expr, a, a, 0, false);
				return nullptr;
			} // if()

			else { // 確定有第三個參數, 接下來要看有沒有第四個, 有就是錯, 沒有就計算結果輸出答案
				++element_count; // 表示現在有三個參數
				if (args->cdr->cdr->cdr->val != "nil") {
					// 含第四個參數
					HandleCaculateError(++element_count, expr->car->val, "no return value");
					eval_error = true;
					return nullptr;
				} // if()

				else {
					TreeNode* args3 = args->cdr->cdr->car;
					return Eval(args3);
				} // else()
			} // else()
		} // else if()

		// scheme中只有#f跟nil是false, 其他都是true
		else return Eval(args2);

	} // Eval_if()

	TreeNode* Eval_cond(TreeNode* expr) {
		TreeNode* clause = expr->cdr;

		if (clause->val == "nil") {
			// empty cond
			cout << "> ERROR (COND format) : ";
			int a = 0;
			Pretty_print(expr, a, a, 0, false);
			eval_error = true;
			return nullptr;
		}

		// 先檢查clause格式完全正確
		TreeNode* tmp = clause;
		while (tmp->val != "nil") {
			// check每個clause是不是LIST
			if (tmp->car->type != LIST) {
				cout << "> ERROR (COND format) : ";
				int a = 0;
				Pretty_print(expr, a, a, 0, false);
				eval_error = true;
				return nullptr;
			} // if()

			TreeNode* current_clause = tmp->car;

			// clause must be a list
			if (current_clause == nullptr || current_clause->type != LIST) {
				cout << "> ERROR (COND format) : ";
				int a = 0;
				Pretty_print(expr, a, a, 0, false);
				eval_error = true;
				return nullptr;
			} // if()

			TreeNode* test = current_clause->car;
			TreeNode* exprs = current_clause->cdr;

			// clause must have at least 1 expression
			if (exprs->val == "nil") {
				cout << "> ERROR (COND format) : ";
				int a = 0;
				Pretty_print(expr, a, a, 0, false);
				eval_error = true;
				return nullptr;
			} // if()

			// (cond (#t 1 2)) 後面帶兩個參數會算出4, 無論true跟false, 只要確定後面帶一個參數就ok
			if (GetTotalArgs(current_clause) < 3) {
				cout << "> ERROR (COND format) : ";
				int a = 0;
				Pretty_print(expr, a, a, 0, false);
				eval_error = true;
				return nullptr;
			} // if()

			tmp = tmp->cdr;
		} // while()

		while (clause->val != "nil") {
			TreeNode* current_clause = clause->car;
			TreeNode* test = current_clause->car;
			TreeNode* exprs = current_clause->cdr;

			// else clause: must be last
			if (test->type == ATOM && test->val == "else" && IsLastClause(clause)) {
				TreeNode* result = nullptr;
				while (exprs->val != "nil") {
					result = Eval(exprs->car);
					if (eval_error) return nullptr;
					exprs = exprs->cdr;
				} // while()
				return result;
			} // if()


			// evaluate test
			TreeNode* test_result = Eval(test);
			if (eval_error) return nullptr;

			if (IsTrue(test_result)) {
				TreeNode* result = nullptr;
				while (exprs->val != "nil") {
					result = Eval(exprs->car);
					if (eval_error) return nullptr;
					exprs = exprs->cdr;
				} // while()

				return result;
			} // if()

			clause = clause->cdr;
		} // while()

		// 如果運算結果都是false, 後面沒clause了也沒else, 要輸出error no return
		if (clause->val == "nil") {
			cout << "> ERROR (no return value) : ";
			int a = 0;
			Pretty_print(expr, a, a, 0, false);
			eval_error = true;
			return nullptr;
		} // if()

	} // Eval_cond()


	// -------------------------------------------------------------------------------

	// Project 2-4 
	TreeNode* Eval_begin(TreeNode* expr) {
		TreeNode* args = expr->cdr;
		TreeNode* result = nullptr;

		// 至少要有一個參數
		if (!expr->cdr || expr->cdr->val == "nil") {
			HandleCaculateError(0, expr->car->val, "not enough args");
			eval_error = true;
			return nullptr;
		} // if()

		while (args->val != "nil") {
			result = Eval(args->car);
			if (eval_error) return nullptr;
			args = args->cdr;
		} // while()

		return result;
	} // Eval_begin()

	TreeNode* Eval_and(TreeNode* expr) {
		// 至少要有兩個變數比較
		int element_count = 0;
		TreeNode* args = expr->cdr;

		// 確定至少要有兩個變數
		if (!expr->cdr || expr->cdr->val == "nil" || expr->cdr->cdr->val == "nil") {
			HandleCaculateError(element_count, expr->car->val, "not enough args");
			eval_error = true;
			return nullptr;
		} // if()

		TreeNode* result = new TreeNode(ATOM, "#t");

		// 確定至少有兩個變數後, 就一直計算每個argument, 只要遇到false就立刻return, 否則算到最後return最後一個
		while (args->val != "nil") {
			result = Eval(args->car);
			if (eval_error) return nullptr;

			if (result->val == "nil") return result; // 提早結束
			args = args->cdr;
		} // while()

		return result;
	} // Eval_and()

	TreeNode* Eval_or(TreeNode* expr) {
		// 至少要有兩個變數比較
		int element_count = 0;
		TreeNode* args = expr->cdr;

		// 確定至少要有兩個變數
		if (!expr->cdr || expr->cdr->val == "nil" || expr->cdr->cdr->val == "nil") {
			HandleCaculateError(element_count, expr->car->val, "not enough args");
			eval_error = true;
			return nullptr;
		} // if()

		// 確定至少有兩個變數後, 就一直計算每個argument, 只要遇到false就立刻return, 否則算到最後return最後一個
		while (args->val != "nil") {
			TreeNode* result = Eval(args->car);
			if (eval_error) return nullptr;

			if (result->val != "nil") return result; // 提早結束
			args = args->cdr;
		} // while()

		return new TreeNode(ATOM, "nil");
	} // Eval_or()

	TreeNode* Eval_atom(TreeNode* expr) {

		if (!expr->cdr || expr->cdr->val == "nil" || expr->cdr->cdr->val != "nil") {
			HandleCaculateError(0, expr->car->val, "not enough args");
			return nullptr;
		}

		TreeNode* arg = Eval(expr->cdr->car);
		if (eval_error) return nullptr;
		else if (arg->type == ATOM) return new TreeNode(ATOM, "#t", nullptr, nullptr);
		else return new TreeNode(ATOM, "nil", nullptr, nullptr);

	} // eval_atom()

	/*
	==================================================================================
	 區隔一下: 下面是給這些內部函式用的輔助函式
	==================================================================================
	*/

	// 是不是內建語法關鍵字(像是 cons cdr car string? > .....)
	bool IsSyntaxForm(string str) {
		if (str == "quote" || str == "cons" || str == "define" || str == "list" || str == "car" || str == "cdr" ||
			str == "pair?" || str == "null?" || str == "integer?" || str == "real?" || str == "number?" ||
			str == "string?" || str == "boolean?" || str == "symbol?" ||
			str == "+" || str == "-" || str == "*" || str == "/" || str == "not" ||
			str == ">" || str == "<" || str == ">=" || str == "<=" || str == "=" ||
			str == "string-append" || str == "string>?" || str == "string<?" || str == "string=?" ||
			str == "eqv?" || str == "equal?" || str == "if" || str == "cond" || str == "begin" || str == "and" || str == "or"||
			str == "atom?") {
			return true;
		} // if()

		else return false;
	} // IsSyntaxForm()

	// 是不是變數名稱(像是 a、hello、s_34)
	bool IsVariableName(string str) {
		if (str == "" || IsNumForm(str) || str == "nil" || str == "#t" || str[0] == '\"') return false;
		else return true;
	} // IsVariableName()

	// 是不是字串格式
	bool IsStringForm(string str) {
		if (str.front() != '\"' || str.back() != '\"') return false;
		else return true;
	} // IsStringForm()

	// 是不是數字形式
	bool IsNumForm(string str) {
		bool hasInteger = false;
		int count_dot = 0; // 如果超過一個點, 就不是數字
		for (int i = 0; i < str.size(); i++) {
			if (str[i] != '+' && str[i] != '-' &&
				str[i] != '.' && (str[i] < '0' || str[i] > '9')) {
				return false;
			} // if()

			if (str[i] >= '0' && str[i] <= '9') hasInteger = true;
			if (str[i] == '.') count_dot++;
		} // for()

		// 超過一個dot
		if (count_dot > 1) return false;

		// 只有符號，沒有數字
		if (NOT hasInteger) return false;

		return true;
	} // IsNumForm()

	// 是不是浮點數
	bool IsFloat(string num) {
		for (const auto& i : num) {
			if (i == '.') return true;
		} // for()

		return false;
	} // IsFloat()

	// 把小數修到只有後三位
	string FormatFloatForm(double num) {
		// 因為在運算時使用double, 最後輸出輸出要轉string
		// C++中, double運算時, 會把無意義的小數點省略, 而且to_string()會把它補到小數後六位
		// 所以我自己寫一個FormatFloatForm(), 讓他保持後三位

		ostringstream oss;
		oss << fixed << setprecision(3) << num;
		string result = oss.str();

		return result;

	} // FormatFloatForm()

	// 處理計算式中有錯誤格式發生的時候
	void HandleCaculateError(int element_count, string operators, string operand) {
		// 運算元不足2
		if (element_count == 0) cout << "> ERROR (incorrect number of arguments) : " << operators;

		// 除數不能為0
		else if (operators == "/" && operand == "0") cout << "> ERROR (division by zero) : /";

		// if的變數太多, 超過四個(if #t 5 6 7)
		else if (operators == "if" && element_count == -1) cout << "> ERROR (no return value) : ";

		// 專為cond設計輸出


		// 運算中出現不符合運算的變數
		else cout << "> ERROR (" << operators << " with incorrect argument type) : ";
	} // HandleCaculateError()

	// 給Eval_number_compare()用的比較器
	bool NumberComparor(double num1, double num2, string op) {
		if (op == ">") return num1 > num2;
		else if (op == ">=") return num1 >= num2;
		else if (op == "<") return num1 < num2;
		else if (op == "<=") return num1 <= num2;
		else if (op == "=") return num1 == num2;
		else return false; // 若傳入不合法的比較符號
	} // Comparor()

	// 給Eval_string_compare()用的比較器
	bool StringComparor(string str1, string str2, string op) {
		if (op == "string>?") return str1 > str2;
		else if (op == "string<?") return str1 < str2;
		else if (op == "string=?") return str1 == str2;
		else return false; // 若傳入不合法的比較符號
	} // StringComparor()

	// 給Eval_eqv_Compare()用的比較器
	bool EqvComparor(TreeNode* node1, TreeNode* node2) {
		if (node1 == nullptr || node2 == nullptr) return false;

		// 同一個記憶體位置，代表一樣（特別是複合型別）
		if (node1 == node2) return true;

		// 若兩者都是 atom，則比較型別與值（但 string 例外）
		if (node1->type == ATOM && node2->type == ATOM) {
			// compare boolean、num、symbol是否相同（string 要比內容）
			// val 相等，就當作 eqv? 成立, 然後string要另外判斷

			// string 就 false
			if (IsStringForm(node1->val) || IsStringForm(node2->val)) {
				return false;
			} // if()
			else {
				// 其他 atom，就比值即可
				return node1->val == node2->val;
			} // else()
		} // if()

		// 非 atom，又記憶體不同，那就不相等
		return false;
	} // EqvComparor()

	// 給Eval_equal_Compare()用的比較器
	bool EqualComparor(TreeNode* node1, TreeNode* node2) {
		if (node1 == nullptr && node2 == nullptr)
			return true;

		if (node1 == nullptr || node2 == nullptr)
			return false;

		// 兩個都是 atom
		if (node1->type == ATOM && node2->type == ATOM)
			return node1->val == node2->val;

		// 兩個都是 list/cons：比 car 和 cdr
		return EqualComparor(node1->car, node2->car) && EqualComparor(node1->cdr, node2->cdr);
	} // EqualComparor()

	// 判斷計算結果是否為true
	bool IsTrue(TreeNode* node) {
		return !(node->type == ATOM && node->val == "nil");
	} // IsTrue()

	// 判斷是不是condition最後一個statement
	bool IsLastClause(TreeNode* clause) {
		return clause != nullptr && (clause->cdr == nullptr || clause->cdr->val == "nil");
	} // IsLastClause()

	// Toplevel的判斷
	bool IsTopLevel(TreeNode* node) {
		if (node == original_root) return true;
		else return false;
	} // IsTopLevel()

	int GetTotalArgs(TreeNode* expr) {
		int total_args = 0;
		while (expr != nullptr) {
			++total_args;
			expr = expr->cdr;
		}
		return total_args;
	}

public:
	Evaluator() {}

	// evaluator的主函式
	TreeNode* Eval(TreeNode* expr) {

		if (original_root == expr && expr->type == ATOM &&
			(expr->val == "clean-environment" || expr->val == "exit")) {
			cout << "> #<procedure " << expr->val << ">";
			eval_error = true;
			return nullptr;
		}

		if (expr->type == ATOM && IsVariableName(expr->val)) {
			return Look_up(expr);
		} // if()

		// (cons 3 4)、(list 1 2 3)、
		else if (expr->car != nullptr && expr->car->type == ATOM) {

			TreeNode* head = expr->car;

			if (head->type == ATOM && IsVariableName(head->val) && !IsSyntaxForm(head->val)) {

				// 先檢查是不是clean-environment 或 exit
				if (head->val == "clean-environment" || head->val == "exit") {
					// > 2是因為(exit)會被解析為(exit . nil) 算2
					if (GetTotalArgs(expr) > 2 && head->val == "exit") {
						/* 我加了 head->val == "exit", 現在沒有處理(clean-environment 1)
						   因為他遇到(cons (clean-environment) a)會錯
						   這可能造成隱測...*/
						if (head != original_root->car) {
							cout << "> ERROR (level of EXIT)";
							eval_error = true;
							return nullptr;
						} // if()
						cout << "> ERROR (incorrect number of arguments) : " << head->val;
						eval_error = true;
						return nullptr;
					} // if()

					else if (head->val == "exit") {
						if(head == original_root->car) return expr;
						else {
							cout << "> ERROR (level of EXIT)";
							eval_error = true;
							return nullptr;
						} // else()
					} // else if()

				} // if()

				TreeNode* proc = Look_up(head);

				if (proc && proc->type == ATOM) {
					string val = proc->val;

					if (val.substr(0, 12) == "#<procedure ") {
						// 取出原本的函數名稱
						string builtin_name = val.substr(12, val.length() - 13);

						// 把這個expr的car改成原本的函數名 (ex "myCons" --> "cons")
						expr->car->val = builtin_name;
					} // if()

					else {
						// 這邊是處理(CONS 3 4) 之後再看一下, CONS依舊是CONS, 沒變成cons, 依舊不是syntaxform
						if (head->type == ATOM && IsVariableName(head->val) && !IsSyntaxForm(head->val) && 
							head->val != "clean-environment") {
							TreeNode* rst = Look_up(head);
							if (!rst || rst->val.substr(0, 12) == "#<procedure ") return rst;
							else {
								cout << "> ERROR (attempt to apply non-function) : " << rst->val;
								eval_error = true;
								return nullptr;
							} // else()
						} // if()
					} // else()

				} // if()
			} // if()

			std::string head_val = expr->car->val;

			if (head_val == "quote") return Eval_quote(expr);
			else if (head_val == "define") return Eval_define(expr);
			else if (head_val == "cons") return Eval_cons(expr);
			else if (head_val == "list") return Eval_list(expr);
			else if (head_val == "car") return Eval_car(expr);
			else if (head_val == "cdr") return Eval_cdr(expr);
			else if (head_val == "clean-environment") return Eval_clean_environment(expr);

			// -----------------------
			// Project2-2
			else if (head_val == "pair?") return Eval_pair(expr);
			else if (head_val == "null?") return Eval_null(expr);
			else if (head_val == "symbol?") return Eval_symbol(expr);
			else if (head_val == "number?") return Eval_number(expr);
			else if (head_val == "integer?") return Eval_integer(expr);
			else if (head_val == "real?") return Eval_real(expr);
			else if (head_val == "string?") return Eval_string(expr);
			else if (head_val == "boolean?") return Eval_boolean(expr);

			// + - * /
			else if (head_val == "+") return Eval_add(expr);
			else if (head_val == "-") return Eval_sub(expr);
			else if (head_val == "*") return Eval_mul(expr);
			else if (head_val == "/") return Eval_div(expr);

			// not > < >= <= =
			else if (head_val == "not") return Eval_not(expr);
			else if (head_val == ">" || head_val == "<" || head_val == ">=" ||
				head_val == "<=" || head_val == "=") return Eval_number_compare(expr);

			// string append && compare
			else if (head_val == "string-append") return Eval_string_append(expr);
			else if (head_val == "string>?" || head_val == "string<?" || head_val == "string=?") return Eval_string_compare(expr);

			// eqv and equal
			else if (head_val == "eqv?") return Eval_eqv_compare(expr);
			else if (head_val == "equal?") return Eval_equal_compare(expr);

			// if && cond
			else if (head_val == "if") return Eval_if(expr);
			else if (head_val == "cond") return Eval_cond(expr);

			// begin && and && or
			else if (head_val == "begin") return Eval_begin(expr);
			else if (head_val == "and") return Eval_and(expr);
			else if (head_val == "or") return Eval_or(expr);

			else if (head_val == "atom?") return Eval_atom(expr);

			// not allow (1 2 3) form that is different to project1
			else {
				if (eval_error) return nullptr;

				// 補上如果 expr 是非法 dot pair（例如 (1 . 2)）
				if (expr->type == LIST && expr->cdr && expr->cdr->type != LIST &&
					!(expr->cdr->type == ATOM && expr->cdr->val == "nil")) {
					cout << "> ERROR (non-list) : ";
					int a = 0;
					Pretty_print(expr, a, a, 0, false);
					eval_error = true;
					return nullptr;
				} // if()

				cout << "> ERROR (attempt to apply non-function) : " << head_val;
				eval_error = true;
				return nullptr;
			} // else()

		} // else if()

		// for: ((1)) into (1)
		else if (expr->type == LIST && expr->car != nullptr && expr->cdr->val == "nil" && expr->car->type == LIST) {
			return Eval(expr->car);
		} // else if()

		// 函數應用 ((func ...) args)
		else if (expr->type == LIST && expr->car != nullptr && expr->car->type == LIST && expr->cdr != nullptr && expr->cdr->val != "nil") {

			TreeNode* fn = Eval(expr->car);
			if (eval_error) return nullptr;
			TreeNode* args = expr->cdr;

			if (fn != nullptr && fn->type == ATOM && fn->val.substr(0, 12) == "#<procedure ") {
				string builtin_name = fn->val.substr(12, fn->val.length() - 13);

				TreeNode* new_expr = new TreeNode();
				new_expr->type = LIST;

				TreeNode* new_car = new TreeNode();
				new_car->type = ATOM;
				new_car->val = builtin_name;

				new_expr->car = new_car;
				new_expr->cdr = args;

				return Eval(new_expr);
			} // if()
			else {
				cout << "> ERROR (attempt to apply non-function) : ";
				int a = 0;
				Pretty_print(fn, a, a, 0, false);
				eval_error = true;
				return nullptr;
			} // else()
		} // else if()

		else return expr;

	} // Eval()

	void Reset_eval_error() {
		eval_error = false;
	} // Reset_eval_error()

	void Reset_clear_env() {
		clear_env = false;
	} // Reset_clear_env()

	bool IsEvalError() {
		return eval_error;
	} // IsEvalError()

	void Reset_Original_Root(TreeNode* root) {
		original_root = root;
	} // Reset_Original_Root()

};

int main() {

	cout << "Welcome to OurScheme!" << endl << endl;
	string uTestNum = ReadLine();  // 讀掉 uTestNum 那行
	string input = ReadLine();

	Lexer myLexer(input);
	Parser myParser(&myLexer);
	Evaluator evaluator;

	bool isPrint = false, has_error = false, exit = false;
	int line = 1, column = 1, count = 0, level = 1;

	while (true) {
		TreeNode* root = myParser.Parse(isPrint, has_error, line, column, count, level, exit);
		if (exit) break;

		if (root && !has_error) {
			evaluator.Reset_Original_Root(root);
			TreeNode* result = evaluator.Eval(root);
			if (!evaluator.IsEvalError()) Pretty_print(result, line, column);
			else { // 如果有eval錯誤, reset line column
				line = 1, column = 1;
			}
			cout << "\n\n";
			isPrint = true;
			evaluator.Reset_eval_error();
			evaluator.Reset_clear_env();
			quote_exit = false;
		}
		if (root) delete root;
	} // while()

	cout << endl << "Thanks for using OurScheme!";
	return 0;

} // main()