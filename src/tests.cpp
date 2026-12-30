#include "app.hpp"

#include <chrono>
#include <iostream>
#include <source_location>
#include <sstream>
#include <string>
#include <vector>

using namespace app;

namespace {

    int g_passed = 0;
    int g_failed = 0;

    void check( bool cond, const char *what,
                std::source_location loc = std::source_location::current() ) {
        if ( cond ) {
            ++g_passed;
            return;
        }
        ++g_failed;
        std::cerr << "FAIL: " << loc.file_name() << ":" << loc.line()
                  << " CHECK(" << what << ")\n";
    }

    template <typename Exc, typename Fn>
    void
    check_throws( Fn fn, const char *what,
                  std::source_location loc = std::source_location::current() ) {
        try {
            fn();
            ++g_failed;
            std::cerr << "FAIL: " << loc.file_name() << ":" << loc.line()
                      << " expected " << what << ", but nothing was thrown\n";
        } catch ( const Exc & ) {
            ++g_passed;
        } catch ( const std::exception &e ) {
            ++g_failed;
            std::cerr << "FAIL: " << loc.file_name() << ":" << loc.line()
                      << " expected " << what << ", got: " << e.what() << "\n";
        } catch ( ... ) {
            ++g_failed;
            std::cerr << "FAIL: " << loc.file_name() << ":" << loc.line()
                      << " expected " << what << ", got unknown exception\n";
        }
    }

    year_month_day d( int y, unsigned m, unsigned day_ ) {
        return year_month_day{ year{ y }, month{ m }, day{ day_ } };
    }

    void test_parse_valid_new_format() {
        TopicWork tw( "\"Иванов Иван\" \"Разработка парсера\" 2026.09.13" );
        check( tw.student_name == "Иванов Иван",
               "student_name == Иванов Иван" );
        check( tw.topic_name == "Разработка парсера",
               "topic_name == Разработка парсера" );
        check( tw.date == d( 2026, 9, 13 ), "date == 2026.09.13" );
    }

    void test_parse_valid_old_format() {
        TopicWork tw( "\"Петрова Анна\" topic: \"Алгоритмы сортировки\" date: "
                      "2026.09.14" );
        check( tw.student_name == "Петрова Анна",
               "student_name == Петрова Анна" );
        check( tw.topic_name == "Алгоритмы сортировки",
               "topic_name == Алгоритмы сортировки" );
        check( tw.date == d( 2026, 9, 14 ), "date == 2026.09.14" );
    }

    void test_parse_invalid_no_quotes() {
        check_throws<ParseError>(
            []() { (void)TopicWork( "Иванов Иван тема 2026.09.13" ); },
            "ParseError on line without quotes" );
    }

    void test_parse_invalid_date() {
        check_throws<ValidationError>(
            []() { (void)TopicWork( "\"А\" \"Тема\" 2026.13.40" ); },
            "ValidationError on invalid date" );
    }

    void test_ctor_invalid_date() {
        check_throws<ValidationError>(
            []() { (void)TopicWork( "А", "Тема", d( 2026, 2, 30 ) ); },
            "ValidationError on invalid date in ctor" );
    }

    void test_empty_name_rejected() {
        check_throws<ValidationError>(
            []() { (void)TopicWork( "", "Тема", d( 2026, 1, 1 ) ); },
            "ValidationError on empty student_name" );
        check_throws<ValidationError>(
            []() { (void)TopicWork( "А", "", d( 2026, 1, 1 ) ); },
            "ValidationError on empty topic_name" );
    }

    void test_load_ist_skips_empty_and_parses() {
        std::istringstream iss( "\n\"А\" \"Т\" 2026.01.01\n\n" );
        TopicsWorks db;
        db.load_ist( iss );
        check( db.size() == 1, "db.size() == 1" );
        check( db[0].student_name == "А", "db[0].student_name == А" );
    }

    void test_load_ist_invalid_line_throws() {
        std::istringstream iss( "bad line\n" );
        TopicsWorks db;
        check_throws<ParseError>( [&]() { db.load_ist( iss ); },
                                  "ParseError on invalid line in load_ist" );
    }

    void test_load_file_not_found() {
        TopicsWorks db;
        check_throws<FileError>(
            [&]() { db.load_file( "__definitely_not_exists__.txt" ); },
            "FileError on missing file" );
    }

    void test_parse_filter_range_valid() {
        auto r = parse_filter_range( "2026.01.01 2026.12.31" );
        check( r.has_value(), "filter range has value" );
        check( r->first == d( 2026, 1, 1 ),
               "filter range start == 2026.01.01" );
        check( r->second == d( 2026, 12, 31 ),
               "filter range end == 2026.12.31" );
    }

    void test_parse_filter_range_dash() {
        check( !parse_filter_range( "-" ).has_value(), "dash resets filter" );
    }

    void test_parse_filter_range_invalid_order() {
        check_throws<ValidationError>(
            []() { (void)parse_filter_range( "2026.12.31 2026.01.01" ); },
            "ValidationError on reversed filter range" );
    }

    void test_parse_filter_range_invalid_format() {
        check_throws<ValidationError>(
            []() { (void)parse_filter_range( "2026.01.01" ); },
            "ValidationError on single date in filter" );
        check_throws<ValidationError>(
            []() { (void)parse_filter_range( "abc" ); },
            "ValidationError on non-date filter" );
    }

    void test_parse_mode_valid_and_invalid() {
        check( parse_mode( "5", 7 ) == 5, "parse_mode 5" );
        check( parse_mode( "0", 7 ) == 0, "parse_mode 0" );
        check_throws<MenuError>( []() { (void)parse_mode( "8", 7 ); },
                                 "MenuError on mode 8" );
        check_throws<MenuError>( []() { (void)parse_mode( "-1", 7 ); },
                                 "MenuError on mode -1" );
        check_throws<MenuError>( []() { (void)parse_mode( "abc", 7 ); },
                                 "MenuError on abc" );
        check_throws<MenuError>( []() { (void)parse_mode( "1.5", 7 ); },
                                 "MenuError on 1.5" );
    }

    void test_sort_by_fields_asc_desc() {
        TopicsWorks db;
        db.add( "\"А\" \"Тема2\" 2026.01.02" );
        db.add( "\"Б\" \"Тема1\" 2026.01.01" );
        db.add( "\"В\" \"Тема3\" 2026.01.03" );

        db.sort_by( 1 );
        check( db[0].student_name == "А", "sort by student_name asc" );

        db.sort_by( -1 );
        check( db[0].student_name == "В", "sort by student_name desc" );

        db.sort_by( 2 );
        check( db[0].topic_name == "Тема1", "sort by topic_name asc" );

        db.sort_by( 3 );
        check( db[0].date == d( 2026, 1, 1 ), "sort by date asc" );
    }

    void test_sort_by_invalid_key() {
        TopicsWorks db;
        check_throws<ValidationError>( [&]() { db.sort_by( 4 ); },
                                       "ValidationError on sort key 4" );
        check_throws<ValidationError>( [&]() { db.sort_by( -4 ); },
                                       "ValidationError on sort key -4" );
    }

    void test_filter_by_date() {
        TopicsWorks db;
        db.add( "\"А\" \"Т1\" 2026.01.01" );
        db.add( "\"Б\" \"Т2\" 2026.02.01" );
        db.add( "\"В\" \"Т3\" 2026.03.01" );

        auto f = db.filter_by_date( d( 2026, 1, 15 ), d( 2026, 3, 1 ) );
        check( f.size() == 2, "filtered size == 2" );
        check( f[0].student_name == "Б", "filtered[0] == Б" );
        check( f[1].student_name == "В", "filtered[1] == В" );
    }

    void test_filter_invalid_range() {
        TopicsWorks db;
        check_throws<ValidationError>(
            [&]() {
                (void)db.filter_by_date( d( 2026, 3, 1 ), d( 2026, 1, 1 ) );
            },
            "ValidationError on reversed filter range" );
    }

    void test_menu_handles_invalid_input() {
        std::istringstream in( "9\nabc\n0\n" );
        std::ostringstream out;
        std::ostringstream err;
        Menu menu( in, out, err );
        menu.start();
        check( out.str().find( "Ошибка" ) != std::string::npos,
               "menu prints Ошибка on invalid input" );
    }

    struct TestCase {
        const char *name;
        void ( *fn )();
    };

} // namespace

int main( int argc, char **argv ) {
    const bool quiet = argc > 1 && std::string( argv[1] ) == "-q";

    std::vector<TestCase> tests = {
        { "parse_valid_new_format", test_parse_valid_new_format },
        { "parse_valid_old_format", test_parse_valid_old_format },
        { "parse_invalid_no_quotes", test_parse_invalid_no_quotes },
        { "parse_invalid_date", test_parse_invalid_date },
        { "ctor_invalid_date", test_ctor_invalid_date },
        { "empty_name_rejected", test_empty_name_rejected },
        { "load_ist_skips_empty_and_parses",
          test_load_ist_skips_empty_and_parses },
        { "load_ist_invalid_line_throws", test_load_ist_invalid_line_throws },
        { "load_file_not_found", test_load_file_not_found },
        { "parse_filter_range_valid", test_parse_filter_range_valid },
        { "parse_filter_range_dash", test_parse_filter_range_dash },
        { "parse_filter_range_invalid_order",
          test_parse_filter_range_invalid_order },
        { "parse_filter_range_invalid_format",
          test_parse_filter_range_invalid_format },
        { "parse_mode_valid_and_invalid", test_parse_mode_valid_and_invalid },
        { "sort_by_fields_asc_desc", test_sort_by_fields_asc_desc },
        { "sort_by_invalid_key", test_sort_by_invalid_key },
        { "filter_by_date", test_filter_by_date },
        { "filter_invalid_range", test_filter_invalid_range },
        { "menu_handles_invalid_input", test_menu_handles_invalid_input },
    };

    int failed_cases = 0;

    for ( const auto &t : tests ) {
        const int before_failed = g_failed;

        if ( !quiet )
            std::cout << "[ RUN      ] " << t.name << '\n';

        t.fn();

        const bool ok = ( g_failed == before_failed );
        if ( !ok )
            ++failed_cases;

        if ( !quiet )
            std::cout << ( ok ? "[       OK ] " : "[  FAILED  ] " ) << t.name
                      << '\n';
    }

    std::cout << "Passed checks: " << g_passed
              << ", Failed checks: " << g_failed
              << ", Failed test cases: " << failed_cases << '\n';

    return g_failed == 0 ? 0 : 1;
}