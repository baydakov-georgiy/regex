#include <iostream>
#include <iomanip>
#include <vector>
#include <cassert>
#include <array>

//typedef char FSMColumn[127];

typedef int FSMIndex;

#define FSM_COLUMN_SIZE 130
#define FSM_FINISH_STATE 0
#define FSM_INITIAL_STATE 1
#define FSM_ENDLINE 128

class FSMColumn {
    std::array<FSMIndex, FSM_COLUMN_SIZE> column;
    public:
        FSMColumn() : column() {};

        void fill_range(int start, int end, FSMIndex state)
        {
            if (start > end)
            {
                int tmp = start;
                start = end;
                end = tmp;
            }

            for (int i = start; i <= end; i++)
            {
                column[i] = state;
            }
        }

        FSMIndex get(FSMIndex index) const
        {
            assert(index >= 0 && index < FSM_COLUMN_SIZE);
            return column[index];
        }

        void set(FSMIndex index, FSMIndex value)
        {
            assert(index >= 0 && index < FSM_COLUMN_SIZE);
            column[index] = value;
        }
};

class Regex {
    public:
        std::vector<FSMColumn> table;

        Regex() : table() {}

        void push(const FSMColumn &state)
        {
            table.push_back(state);
        }

        void dump() const
        {
            for (int i = 0; i < FSM_COLUMN_SIZE; i++)
            {
                std::cout << std::setw(3) << std::setfill('0') << i << ": ";
                for (size_t j = 0; j < table.size(); j++)
                {
                    std::cout << table[j].get(i) << " ";
                }
                std::cout << std::endl;
            }
        }

        void compile(std::string regexp)
        {
            // error state
            push(FSMColumn());

            for (size_t i = 0; i < regexp.length(); i++)
            {
                FSMColumn col = FSMColumn();
                char sym = regexp[i];
                switch (sym) {
                case '$':
                    col.set(FSM_ENDLINE, table.size() + 1);
                    break;
                case '.':
                    col.fill_range(0, 127, table.size() + 1);
                default: col.set(sym, table.size() + 1);
                    break;
                }
                push(col);
            }

            // success state
            push(FSMColumn());

            // DEBUG
            dump();
        }

        bool match_str(std::string exp)
        {
            FSMIndex state = FSM_INITIAL_STATE;
            for (char event : exp)
            {
                if (state == FSM_FINISH_STATE || (size_t) state >= table.size())
                    break;
                state = table[state].get(event);
            }

            if (state == FSM_FINISH_STATE)
                return false;
            if ((size_t) state < table.size() - 1)
                state = table[state].get(FSM_ENDLINE);
            return (size_t) state >= table.size() - 1;
        }
};

int main() {
    FSMColumn column = FSMColumn();
    Regex reg = Regex();
    reg.compile("a.c$");
    std::string inputs[] = { "hello", "abc", "aGc", "ac", "abcdefh" };
    for (auto &str : inputs)
    {
        std::cout << str << " -> " << reg.match_str(str) << std::endl;
    }

    return 0;
}
