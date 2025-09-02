#include <iostream>
#include <string>
#include <vector>
#include <cassert>
#include <stack>
#include <set>

#define EPSILON_EVENT 0

enum TokenType {
    CONCAT, // ab
    CHAR, // x
    DOT, // .
    ALT, // |
    QUESTION, // ?
    LPAREN, // (
    RPAREN, // )
    STAR, // *
    PLUS, // +
};

const std::string token_type_to_str(TokenType type) {
    switch(type) {
    case CONCAT: return "CONCAT";
    case CHAR: return "CHAR";
    case DOT: return "DOT";
    case ALT: return "ALT";
    case QUESTION: return "QUESTION";
    case LPAREN: return "LPAREN";
    case RPAREN: return "RPAREN";
    case STAR: return "STAR";
    case PLUS: return "PLUS";
    default: assert(0 && "token_type_to_str: Illegaly type");
    }
}

int priority(TokenType type)
{
    switch(type) {
    case STAR:
    case PLUS:
    case QUESTION:
        return 3;
    case CONCAT:
        return 2;
    case ALT:
        return 1;
    default:
        return 0;
    }
}

struct Token {
    TokenType type;
    char value;
    Token(TokenType t, char v = 0) : type(t), value(v) {};
    const std::string as_str() {
        return "Token: " + token_type_to_str(type) + ", Value: " + value;
    }
    static bool is_token(char c)
    {
        return (c == '.' || c == '+' || c == '?' || c == '*' || c == '(' ||
                c == ')' || c == '|');
    }
};

bool token_can_concat(Token token)
{
    TokenType t = token.type;
    return (t == CHAR || t == DOT || t == RPAREN || t == STAR || t == PLUS || t == QUESTION);
}

std::vector<Token> tokenize(const std::string &regex)
{
    std::vector<Token> tokens;
    for (size_t i = 0; i < regex.size(); i++)
    {
        if (regex[i] == '\\')
        {
            i++;
            if (i >= regex.size())
                assert(0 && "tokenize: nothing to escape (end of string)");
            tokens.emplace_back(CHAR, regex[i]);
            goto concat;
        }

        switch (regex[i]) {
        case '.': tokens.emplace_back(DOT); break;
        case '?': tokens.emplace_back(QUESTION); break;
        case '+': tokens.emplace_back(PLUS); break;
        case '*': tokens.emplace_back(STAR); break;
        case '|': tokens.emplace_back(ALT); break;
        case '(': tokens.emplace_back(LPAREN); break;
        case ')': tokens.emplace_back(RPAREN); break;
        default: tokens.emplace_back(CHAR, regex[i]); break;
        }

concat:
        if (i + 1 < regex.size())
        {
            char next = regex[i + 1];
            bool next_can_concat = next == '.' || next == '(' || !Token::is_token(next);
            if (token_can_concat(tokens.back()) && next_can_concat)
            {
                tokens.emplace_back(CONCAT);
            }
        }
    }


    return tokens;
}

std::vector<Token> postfix(const std::vector<Token>& tokens)
{
    std::vector<Token> output;
    std::stack<Token> stack;

    for (auto &token : tokens)
    {
        switch (token.type) {
            case CHAR:
            case DOT:
                output.push_back(token);
                break;
            case LPAREN:
                stack.push(token);
                break;
            case RPAREN:
                while (!stack.empty() && stack.top().type != LPAREN)
                {
                    output.push_back(stack.top());
                    stack.pop();
                }
                assert(!stack.empty());
                stack.pop();
                break;
            default:
                while (!stack.empty() && priority(stack.top().type) >= priority(token.type))
                {
                    if (stack.top().type == LPAREN)
                        assert(0 && "LPAREN is not closed '(' !");
                    output.push_back(stack.top());
                    stack.pop();
                }
                stack.push(token);
                break;

        }
    }

    while (!stack.empty()) {
        output.push_back(stack.top());
        stack.pop();
    }

    return output;
}

struct State {
    char c;
    State *out1, *out2;
    bool is_match;
    State(char c = 0, bool match = false) :
        c(c), out1(nullptr), out2(nullptr), is_match(match) {};
};

struct Fragment {
    State *start;
    std::vector<State**> out;
    Fragment(State *s, std::vector<State**> o) : start(s), out(o) {};
};

void connect(std::vector<State**> out_states, State* target)
{
    for (auto state : out_states)
    {
        *state = target;
    }
}

std::vector<State**> append(const std::vector<State**>& a, const std::vector<State**>& b)
{
    std::vector<State**> res = a;
    res.insert(res.end(), b.begin(), b.end());
    return res;
}

Fragment build_char(char c)
{
    State* s = new State(c);
    return Fragment(s, {&s->out1});
}

Fragment build_star(Fragment f)
{
    State* s = new State();
    connect(f.out, s);
    s->out1 = f.start;
    return Fragment(s, {&s->out2});
}

State *compile(const std::vector<Token>& postfix)
{
    std::stack<Fragment> st;

    for (auto token : postfix)
    {
        switch (token.type) {
        case CHAR: {
            State *s = new State(token.value);
            Fragment frag = Fragment(s, {&s->out1});
            st.push(frag);
            break;
        }
        case DOT: {
            State *s = new State('.');
            Fragment frag = Fragment(s, {&s->out1});
            st.push(frag);
            break;
        }
        case CONCAT: {
            Fragment e2 = st.top(); st.pop();
            Fragment e1 = st.top(); st.pop();
            connect(e1.out, e2.start);
            Fragment frag = Fragment(e1.start, e2.out);
            st.push(frag);
            break;
        }
        case STAR: {
            Fragment e = st.top(); st.pop();
            State *s = new State();
            s->out1 = e.start;
            connect(e.out, s);
            Fragment frag = Fragment(s, {&s->out2});
            st.push(frag);
            break;
        }
        case PLUS: {
            Fragment e = st.top(); st.pop();
            State *s = new State();
            s->out1 = e.start;
            connect(e.out, s);
            Fragment frag = Fragment(e.start, {&s->out2});
            st.push(frag);
            break;
        }
        case QUESTION: {
            Fragment e = st.top(); st.pop();
            State *s = new State();
            s->out1 = e.start;
            Fragment frag = Fragment(s, append(e.out, {&s->out2}));
            st.push(frag);
            break;
        }
        case ALT: {
            Fragment e2 = st.top(); st.pop();
            Fragment e1 = st.top(); st.pop();
            State *s = new State();
            s->out1 = e1.start;
            s->out2 = e2.start;
            Fragment frag = Fragment(s, append(e1.out, e2.out));
            st.push(frag);
            break;
        }
        default:
            assert(0 && "Invalid token");
        }
    }


    Fragment f = st.top(); st.pop();
    State *finish = new State();
    finish->is_match = true;
    connect(f.out, finish);
    return f.start;
}

void add_state(std::set<State*>& states, State *s)
{
    if (!s || states.count(s)) return;
    states.insert(s);
    if (s->c == EPSILON_EVENT)
    {
        add_state(states, s->out1);
        add_state(states, s->out2);
    }
}

bool match(State *start, const std::string& regex)
{
    std::set<State*> current, next;
    add_state(current, start);
    for (char c : regex)
    {
        next.clear();
        for (auto st : current)
        {
            if (st->c == c || st->c == '.')
                add_state(next, st->out1);
        }
        current = next;
    }

    for (auto st : current)
    {
        if (st->is_match) return true;
    }

    return false;
}

int main() {
    const std::string regex = "a*\\.txt";
    std::vector<Token> tokens = tokenize(regex);
    std::vector<Token> pst = postfix(tokens);
    for (auto &token : pst)
    {
        std::cout << token.as_str() << std::endl;
    }

    State *reg = compile(pst);
    const std::string words[] = {
        "hello world",
        "a.txt",
        "aaaa.txt",
        "aaabtxt",
        "aaa",
        "a*",
        "aaaaa",
        "abc",
        "abcagg",
        "adcadcadcadc",
        "dogdog",
        "dog",
        "abcabc",
        "abcab",
        "abc abc",
        ""
    };

    for (auto word : words)
    {
        std::cout << word << " => " << match(reg, word) << std::endl;
    }
    
    return 0;
}
