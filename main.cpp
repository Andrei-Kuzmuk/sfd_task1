// Кузьмук Андрей Андреевич КИ25-08б
// Вариант 11
/*
    В рамках работы студенту необходимо разработать программу, формиру-
    ющую программный объект на основании его описания в виде текстовой стро-
    ки.
    В строке задается тип объекта и его свойства. Свойства могут иметь раз-
    личные типы данных (целый, дробный, строковый, дата, время). Строковые
    свойства выделяются кавычками. Дата описывается в формате гггг.мм.дд и за-
    писывается без кавычек. Время описывается в формате чч:мм.
    Друг от друга свойства отделяются группой из одного или более пробе-
    лов.
    Разработанная программа должна корректно обрабатывать различные ва-
    рианты корректных входных данных (обработку ошибок можно не выполнять).
*/
// Темы работ: имя студента (строка), название темы (строка), дата выдачи

#include <algorithm>
#include <chrono>
#include <fstream>
#include <functional>
#include <iostream>
#include <optional>
#include <ranges>
#include <regex>
#include <string>
#include <utility>
#include <vector>

namespace {
    using std::cin;
    using std::cout;
    using std::iostream;
    using std::size_t;
    using std::stoi;
    using std::string;
    using std::chrono::day;
    using std::chrono::month;
    using std::chrono::year;
    using std::chrono::year_month_day;
}; // namespace

bool isNumber( const string &s ) {
    static const std::regex re( R"(^[+-]?(\d+\.?\d*|\.\d+)([eE][+-]?\d+)?$)" );
    return std::regex_match( s, re );
}

struct TopicWork {
    public:
    string student_name = {};
    string topic_name = {};
    year_month_day date = {};
    TopicWork( string student_name, string topic_name, year_month_day date )
        : student_name( std::move( student_name ) ),
          topic_name( std::move( topic_name ) ), date( date ) {}

    TopicWork( string line ) {
        std::regex re(
            R"re("([^"]*)"[^"]*"([^"]*)"\D*(\d{4})\.(\d{2})\.(\d{2}))re" );
        std::smatch m;
        if ( std::regex_search( line, m, re ) ) {
            this->student_name = m[1];
            this->topic_name = m[2];
            this->date = year_month_day{
                year{ stoi( m[3].str() ) },
                month{ static_cast<unsigned>( stoi( m[4].str() ) ) },
                day{ static_cast<unsigned>( stoi( m[5].str() ) ) } };
        }
    }
};
std::ostream &operator<<( std::ostream &os, const TopicWork &obj ) {
    os << "student_name:\t" << obj.student_name << "\ntopic_name:\t"
       << obj.topic_name << "\ndate:\t\t" << obj.date << std::endl;
    return os;
}

class TopicsWorks {
    private:
    std::vector<TopicWork> data;

    public:
    void load_ist( std::istream &ist ) {
        string line;
        while ( std::getline( ist, line ) )
            if ( !line.empty() )
                data.emplace_back( line );
    }

    void load_file( const string &file_name ) {
        std::ifstream file( file_name );
        if ( !file ) {
            std::cerr << "No file\n";
            return;
        }
        string line;
        while ( std::getline( file, line ) )
            if ( !line.empty() )
                data.emplace_back( line );
    }
    ~TopicsWorks() = default;
    TopicWork &operator[]( std::size_t i ) { return data[i]; }
    const TopicWork &operator[]( std::size_t i ) const { return data[i]; }
    size_t size() const { return data.size(); }

    void add( TopicWork tw ) { this->data.push_back( tw ); }
    void add( string tw ) { this->data.emplace_back( tw ); }

    auto begin() { return data.begin(); }
    auto end() { return data.end(); }
    auto begin() const { return data.begin(); }
    auto end() const { return data.end(); }
};
std::ostream &operator<<( std::ostream &os, const TopicsWorks &obj ) {
    size_t size = obj.size();
    for ( size_t i = 0; i < size; ++i )
        os << obj[i] << '\n';
    return os;
}

class Menu {
    private:
    inline static const string help = "Режимы работы:\n"
                                      "0) Выход\n"
                                      "1) Вывести это сообщение\n"
                                      "2) Чтение данных с файла\n"
                                      "3) Чтение данных с консоли\n"
                                      "4) Вывод данных в файл\n"
                                      "5) Вывод данных в консоль\n"
                                      "6) Сортировка\n"
                                      "7) Фильтр\n";
    static const int mod_count = 7;

    TopicsWorks db;
    bool is_filter = false;
    year_month_day filter_a, filter_b;

    void sort() {
        cout << "input sort key:\n"
                "0 - exit; 1 - student_name; 2 - topic_name; 3 - date; "
                "-N - revers sort\n>>> ";
        int n;
        cin >> n;
        if ( std::abs( n ) > 3 ) {
            cout << "Invalid input\n";
            return;
        }
        if ( n == 0 )
            return;

        auto cmp = [n]( const auto &a, const auto &b ) {
            return n < 0 ? a > b : a < b;
        };
        switch ( std::abs( n ) ) {
        case 1:
            std::ranges::sort( db, cmp, &TopicWork::student_name );
            break;
        case 2:
            std::ranges::sort( db, cmp, &TopicWork::topic_name );
            break;
        case 3:
            std::ranges::sort( db, cmp, &TopicWork::date );
            break;
        }
    }

    void set_filter() {
        year_month_day a, b;
        string line;
        cout << "change filter date input range [a, b]\nor del filter input "
                "-\n>>> ";
        cin >> line;
        if ( line[0] == '-' ) {
            this->is_filter = false;
            return;
        }
        std::regex re( R"((\d{4})\.(\d{2})\.(\d{2}))" );
        std::sregex_iterator it( line.begin(), line.end(), re ), end;
        auto get = []( const std::smatch &m ) {
            return year_month_day{
                year{ std::stoi( m[1] ) },
                month{ static_cast<unsigned>( stoi( m[2] ) ) },
                day{ static_cast<unsigned>( stoi( m[3] ) ) } };
        };
        a = get( *it++ );
        b = get( *it );
        if ( a.ok() && b.ok() && a <= b ) {
            this->filter_a = a;
            this->filter_b = b;
            this->is_filter = true;
        } else
            cout << "invalid date\n";
    }

    void print_filter( std::ostream &os ) {
        size_t size = this->db.size();
        for ( size_t i = 0; i < size; ++i ) {
            auto t = this->db[i].date;
            if ( this->filter_a <= t && t <= this->filter_b )
                os << this->db[i] << '\n';
        }
    }

    static bool valid_mod( int n ) { return n >= 0 && n <= mod_count; }

    void mod_dialog( int n ) {
        string line;
        switch ( n ) {
        case 1:
            cout << this->help;
            break;
        case 2:
            cout << "input file name:\n>>> ";
            cin >> line;
            this->db.load_file( line );
            break;
        case 3:
            cout << "input topic work:\n>>> ";
            cin >> line;
            this->db.add( line );
            break;
        case 4: {
            cout << "input file name:\n>>> ";
            cin >> line;
            std::ofstream file( line );
            if ( !file ) {
                std::cerr << "Error: No file\n";
                return;
            }
            if ( this->is_filter )
                this->print_filter( file );
            else
                file << this->db;
            break;
        }
        case 5:
            if ( this->is_filter )
                this->print_filter( cout );
            else
                cout << this->db;
            break;
        case 6:
            this->sort();
            break;
        case 7:
            this->set_filter();
            break;
        }
    }

    public:
    void start() {
        cout << this->help;
        string line;
        while ( 1 ) {
            cout << "input mod:\n>>> ";
            cin >> line;
            if ( isNumber( line ) ) {
                int n = stoi( line );
                if ( valid_mod( n ) ) {
                    if ( n == 0 )
                        return;
                    this->mod_dialog( n );
                } else
                    cout << "0 <= mod <= " << this->mod_count << '\n';
            } else
                cout << "Invalid input\n";
        }
    }
};

int main() {
    auto main_menu = Menu();
    main_menu.start();

    return 0;
}