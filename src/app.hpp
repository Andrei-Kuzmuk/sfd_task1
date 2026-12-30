#pragma once

#include <chrono>
#include <fstream>
#include <iostream>
#include <optional>
#include <regex>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace app {

    using std::chrono::day;
    using std::chrono::month;
    using std::chrono::year;
    using std::chrono::year_month_day;

    class AppError : public std::runtime_error {
        public:
        using std::runtime_error::runtime_error;
    };

    class ParseError : public AppError {
        public:
        using AppError::AppError;
    };

    class ValidationError : public AppError {
        public:
        using AppError::AppError;
    };

    class FileError : public AppError {
        public:
        using AppError::AppError;
    };

    class MenuError : public AppError {
        public:
        using AppError::AppError;
    };

    std::string trim( const std::string &s );
    bool is_number( const std::string &s );
    int parse_int_strict( const std::string &s, const std::string &what );
    int parse_mode( const std::string &s, int mod_count );
    year_month_day parse_date( const std::string &s );

    std::optional<std::pair<year_month_day, year_month_day>>
    parse_filter_range( const std::string &line );

    struct TopicWork {
        std::string student_name;
        std::string topic_name;
        year_month_day date{};

        TopicWork() = default;
        TopicWork( std::string student_name, std::string topic_name,
                   year_month_day date );
        explicit TopicWork( const std::string &line );
    };

    std::ostream &operator<<( std::ostream &os, const TopicWork &obj );

    class TopicsWorks {
        private:
        std::vector<TopicWork> data;

        public:
        void load_ist( std::istream &ist );
        void load_file( const std::string &file_name );

        void add( TopicWork tw );
        void add( const std::string &tw );

        TopicWork &operator[]( std::size_t i ) { return data[i]; }
        const TopicWork &operator[]( std::size_t i ) const { return data[i]; }
        std::size_t size() const { return data.size(); }

        void sort_by( int key );
        std::vector<TopicWork> filter_by_date( year_month_day a,
                                               year_month_day b ) const;

        auto begin() { return data.begin(); }
        auto end() { return data.end(); }
        auto begin() const { return data.begin(); }
        auto end() const { return data.end(); }
    };

    std::ostream &operator<<( std::ostream &os, const TopicsWorks &obj );

    class Menu {
        private:
        inline static const std::string help = "Режимы работы:\n"
                                               "0) Выход\n"
                                               "1) Вывести это сообщение\n"
                                               "2) Чтение данных с файла\n"
                                               "3) Чтение данных с консоли\n"
                                               "4) Вывод данных в файл\n"
                                               "5) Вывод данных в консоль\n"
                                               "6) Сортировка\n"
                                               "7) Фильтр\n";
        static constexpr int mod_count = 7;

        std::istream &in;
        std::ostream &out;
        std::ostream &err;

        TopicsWorks db;
        bool is_filter = false;
        year_month_day filter_a{}, filter_b{};

        std::string read_line( const std::string &prompt );
        void sort_dialog();
        void filter_dialog();
        void print_filter( std::ostream &os );
        void mod_dialog( int n );

        public:
        Menu( std::istream &in = std::cin, std::ostream &out = std::cout,
              std::ostream &err = std::cerr );
        void start();
    };

} // namespace app