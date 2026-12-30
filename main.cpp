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

#include <chrono>
#include <fstream>
#include <iostream>
#include <optional>
#include <regex>
#include <string>
#include <vector>
#include <utility>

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
        topic_name( std::move( topic_name ) ),
        date( date ) {}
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
    os << "student_name: " << obj.student_name
       << "\ntopic_name: " << obj.topic_name << "\ndate: " << obj.date
       << std::endl;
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
                                      "5) Вывод данных в консоль\n";
    static const int mod_count = 5;
    TopicsWorks db;

    static bool valid_mod( int n ) { return n >= 0 && n <= mod_count; }

    void mod_dialog( int n ) {
        string line;
        switch ( n ) {
        case 1: {
            cout << this->help;
            break;
        }
        case 2: {
            cout << "input file name:\n>>> ";
            cin >> line;
            this->db.load_file( line );
            break;
        }
        case 3: {
            cout << "input topic work:\n>>> ";
            cin >> line;
            this->db.add( line );
            break;
        }
        case 4: {
            cout << "input file name:\n>>> ";
            cin >> line;
            std::ofstream file( line );
            if ( !file ) {
                std::cerr << "Error: No file\n";
                return;
            }
            file << this->db;
            break;
        }
        case 5: {
            cout << this->db;
            break;
        }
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