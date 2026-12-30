#include "app.hpp"

#include <algorithm>
#include <cstdlib>
#include <ranges>
#include <sstream>

namespace app {

    std::string trim( const std::string &s ) {
        const auto b = s.find_first_not_of( " \t\r\n" );
        if ( b == std::string::npos )
            return {};
        const auto e = s.find_last_not_of( " \t\r\n" );
        return s.substr( b, e - b + 1 );
    }

    bool is_number( const std::string &s ) {
        static const std::regex re(
            R"(^[+-]?(\d+\.?\d*|\.\d+)([eE][+-]?\d+)?$)" );
        return std::regex_match( s, re );
    }

    int parse_int_strict( const std::string &s, const std::string &what ) {
        const std::string t = trim( s );
        if ( t.empty() )
            throw MenuError( "Пустой ввод для: " + what );
        std::size_t pos = 0;
        int value = 0;
        try {
            value = std::stoi( t, &pos );
        } catch ( const std::exception &e ) {
            throw MenuError( "Некорректное целое число для " + what + ": " + t +
                             " (" + e.what() + ")" );
        }
        if ( pos != t.size() )
            throw MenuError( "Лишние символы после числа для " + what + ": " +
                             t );
        return value;
    }

    int parse_mode( const std::string &s, int mod_count ) {
        const int n = parse_int_strict( s, "режима меню" );
        if ( n < 0 || n > mod_count )
            throw MenuError( "Режим должен быть в диапазоне 0.." +
                             std::to_string( mod_count ) );
        return n;
    }

    year_month_day parse_date( const std::string &s ) {
        static const std::regex re( R"(^(\d{4})\.(\d{2})\.(\d{2})$)" );
        std::smatch m;
        const std::string t = trim( s );
        if ( !std::regex_match( t, m, re ) )
            throw ValidationError( "Некорректный формат даты: " + t );
        try {
            year_month_day d{
                year{ std::stoi( m[1].str() ) },
                month{ static_cast<unsigned>( std::stoi( m[2].str() ) ) },
                day{ static_cast<unsigned>( std::stoi( m[3].str() ) ) } };
            if ( !d.ok() )
                throw ValidationError( "Некорректная дата: " + t );
            return d;
        } catch ( const ValidationError & ) {
            throw;
        } catch ( const std::exception &e ) {
            throw ValidationError( std::string( "Ошибка разбора даты: " ) +
                                   e.what() );
        }
    }

    std::optional<std::pair<year_month_day, year_month_day>>
    parse_filter_range( const std::string &line ) {
        const std::string s = trim( line );
        if ( s == "-" )
            return std::nullopt;

        static const std::regex re( R"((\d{4})\.(\d{2})\.(\d{2}))" );
        std::sregex_iterator it( s.begin(), s.end(), re ), end;
        std::vector<year_month_day> dates;

        for ( ; it != end; ++it ) {
            const auto &m = *it;
            try {
                year_month_day d{
                    year{ std::stoi( m[1].str() ) },
                    month{ static_cast<unsigned>( std::stoi( m[2].str() ) ) },
                    day{ static_cast<unsigned>( std::stoi( m[3].str() ) ) } };
                if ( !d.ok() )
                    throw ValidationError( "Некорректная дата в фильтре: " +
                                           m.str() );
                dates.push_back( d );
            } catch ( const ValidationError & ) {
                throw;
            } catch ( const std::exception &e ) {
                throw ValidationError(
                    std::string( "Ошибка даты в фильтре: " ) + e.what() );
            }
        }

        if ( dates.size() != 2 )
            throw ValidationError(
                "Ожидалось ровно две даты диапазона [a, b]" );
        if ( !( dates[0] <= dates[1] ) )
            throw ValidationError( "Начало диапазона больше конца" );
        return std::make_pair( dates[0], dates[1] );
    }

    static void validate_topic_work( const TopicWork &tw ) {
        if ( tw.student_name.empty() )
            throw ValidationError( "Пустое имя студента" );
        if ( tw.topic_name.empty() )
            throw ValidationError( "Пустое название темы" );
        if ( !tw.date.ok() )
            throw ValidationError( "Некорректная дата" );
    }

    TopicWork::TopicWork( std::string student_name, std::string topic_name,
                          year_month_day date )
        : student_name( std::move( student_name ) ),
          topic_name( std::move( topic_name ) ), date( date ) {
        validate_topic_work( *this );
    }

    TopicWork::TopicWork( const std::string &line ) {
        static const std::regex re(
            R"re("([^"]*)"[^"]*"([^"]*)"\D*(\d{4})\.(\d{2})\.(\d{2}))re" );
        std::smatch m;
        if ( !std::regex_search( line, m, re ) )
            throw ParseError( "Некорректный формат строки: " + line );

        try {
            student_name = m[1].str();
            topic_name = m[2].str();
            date = year_month_day{
                year{ std::stoi( m[3].str() ) },
                month{ static_cast<unsigned>( std::stoi( m[4].str() ) ) },
                day{ static_cast<unsigned>( std::stoi( m[5].str() ) ) } };
        } catch ( const std::exception &e ) {
            throw ParseError( std::string( "Ошибка разбора строки: " ) +
                              e.what() );
        }
        validate_topic_work( *this );
    }

    std::ostream &operator<<( std::ostream &os, const TopicWork &obj ) {
        os << "student_name:\t" << obj.student_name << "\ntopic_name:\t"
           << obj.topic_name << "\ndate:\t\t" << obj.date << '\n';
        return os;
    }

    void TopicsWorks::load_ist( std::istream &ist ) {
        std::string line;
        while ( std::getline( ist, line ) ) {
            if ( !line.empty() )
                data.emplace_back( line );
        }
    }

    void TopicsWorks::load_file( const std::string &file_name ) {
        std::ifstream file( file_name );
        if ( !file )
            throw FileError( "Не удалось открыть файл: " + file_name );
        load_ist( file );
    }

    void TopicsWorks::add( TopicWork tw ) { data.push_back( std::move( tw ) ); }
    void TopicsWorks::add( const std::string &tw ) { data.emplace_back( tw ); }

    void TopicsWorks::sort_by( int key ) {
        if ( key == 0 )
            return;
        const int k = std::abs( key );
        if ( k > 3 )
            throw ValidationError( "Ключ сортировки должен быть от -3 до 3" );

        auto cmp = [key]( const auto &a, const auto &b ) {
            return key < 0 ? b < a : a < b;
        };
        switch ( k ) {
        case 1:
            std::ranges::sort( data, cmp, &TopicWork::student_name );
            break;
        case 2:
            std::ranges::sort( data, cmp, &TopicWork::topic_name );
            break;
        case 3:
            std::ranges::sort( data, cmp, &TopicWork::date );
            break;
        }
    }

    std::vector<TopicWork>
    TopicsWorks::filter_by_date( year_month_day a, year_month_day b ) const {
        if ( !a.ok() || !b.ok() )
            throw ValidationError( "Некорректная дата в диапазоне фильтра" );
        if ( !( a <= b ) )
            throw ValidationError( "Начало диапазона больше конца" );

        std::vector<TopicWork> result;
        for ( const auto &tw : data ) {
            if ( a <= tw.date && tw.date <= b )
                result.push_back( tw );
        }
        return result;
    }

    std::ostream &operator<<( std::ostream &os, const TopicsWorks &obj ) {
        for ( std::size_t i = 0; i < obj.size(); ++i )
            os << obj[i] << '\n';
        return os;
    }

    Menu::Menu( std::istream &in, std::ostream &out, std::ostream &err )
        : in( in ), out( out ), err( err ) {}

    std::string Menu::read_line( const std::string &prompt ) {
        out << prompt;
        std::string line;
        if ( !std::getline( in >> std::ws, line ) )
            throw MenuError( "Ввод прерван (EOF)" );
        return line;
    }

    void Menu::sort_dialog() {
        const std::string line =
            read_line( "input sort key:\n"
                       "0 - exit; 1 - student_name; 2 - topic_name; 3 - date; "
                       "-N - reverse\n>>> " );
        const int key = parse_int_strict( line, "ключа сортировки" );
        db.sort_by( key );
    }

    void Menu::filter_dialog() {
        const std::string line =
            read_line( "change filter date input range [a, b]\n"
                       "or del filter input -\n>>> " );
        const auto range = parse_filter_range( line );
        if ( !range ) {
            is_filter = false;
            return;
        }
        filter_a = range->first;
        filter_b = range->second;
        is_filter = true;
    }

    void Menu::print_filter( std::ostream &os ) {
        if ( !is_filter ) {
            os << db;
            return;
        }
        const auto filtered = db.filter_by_date( filter_a, filter_b );
        for ( const auto &tw : filtered )
            os << tw << '\n';
    }

    void Menu::mod_dialog( int n ) {
        switch ( n ) {
        case 1:
            out << help;
            break;
        case 2: {
            const std::string file_name = read_line( "input file name:\n>>> " );
            db.load_file( file_name );
            break;
        }
        case 3: {
            const std::string line = read_line( "input topic work:\n>>> " );
            db.add( line );
            break;
        }
        case 4: {
            const std::string file_name = read_line( "input file name:\n>>> " );
            std::ofstream file( file_name );
            if ( !file )
                throw FileError( "Не удалось открыть файл для записи: " +
                                 file_name );
            print_filter( file );
            break;
        }
        case 5:
            print_filter( out );
            break;
        case 6:
            sort_dialog();
            break;
        case 7:
            filter_dialog();
            break;
        }
    }

    void Menu::start() {
        out << help;
        while ( true ) {
            out << "input mod:\n>>> ";
            std::string line;
            if ( !std::getline( in >> std::ws, line ) )
                return;
            try {
                const int n = parse_mode( line, mod_count );
                if ( n == 0 )
                    return;
                mod_dialog( n );
            } catch ( const AppError &e ) {
                out << "Ошибка: " << e.what() << '\n';
            } catch ( const std::exception &e ) {
                out << "Неожиданная ошибка: " << e.what() << '\n';
            }
        }
    }

} // namespace app