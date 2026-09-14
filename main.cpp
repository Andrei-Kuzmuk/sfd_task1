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

#include <iostream>
#include <string>
#include <vector>
#include <chrono>


typedef std::string str_t;
typedef std::chrono::year_month_day date_t;


class TopicWork
{
public:
    str_t student_name;
    str_t topic_name;
    date_t date;

    TopicWork(str_t student_name, str_t topic_name, std::chrono::year_month_day date)
    {
        this->student_name = student_name;
        this->topic_name = topic_name;
        this->date = date;
    }
};
std::ostream & operator << ( std::ostream & os, const TopicWork & obj )
{
    os  << "student_name: " << obj.student_name
        << "\ntopic_name:   " << obj.topic_name
        << "\ndate:         " << obj.date
        << std::endl;
    return os;
}


int main()
{
    std::vector<TopicWork> topics_works;

    str_t line;
    str_t buf[2];
    std::size_t begin = 0, end = 0;

    std::cout << "input:" << std::endl;
    while ( std::getline( std::cin, line ) )
    {
        begin = 0;
        for ( int n = 0; n < 2; ++n )
        {
            begin = line.find( '"', begin );
            end = line.find( '"', begin + 1 );
            buf[n] = line.substr( begin + 1, end - begin - 1 );
            begin = end + 1;
        }
        end = line.find( '.', begin );
    
        topics_works.push_back( TopicWork(
            buf[0], buf[1], date_t{
                std::chrono::year  { std::stoi( line.substr( end - 4, 4 ) ) },
                std::chrono::month { (unsigned int)std::stoi( line.substr( end + 1, 2 ) ) },
                std::chrono::day   { (unsigned int)std::stoi( line.substr( end + 4, 2 ) ) }
            }
        ) );
    }
    std::cout << std::endl;
    for ( auto i : topics_works )
        std::cout << i << std::endl;

    return 0;
}