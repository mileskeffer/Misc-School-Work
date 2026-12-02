// demonstrates enum class
// Mikhail Nesterenko
// 10/23/2024


#include <iostream>
#include <cstdlib>

using std::cout; using std::endl;

enum class Week {Monday, Tuesday, Wednesday, Thursday,
      Friday, Saturday, Sunday, number}; 
     // number is to keep track of cardinality


int main(){
   srand(time(nullptr));

   // rand() % Week::number  // <- can't just use this because they are typed
   // need to explictly cast to integer

   Week today = static_cast<Week>(rand() % static_cast<int>(Week::number));
   // Week today = static_cast<Week>(rand() % Week::number);
   
   if(today == Week::Saturday || today == Week::Sunday)
      cout << "It's weekend!\n";
   else
      cout << "It's a workday.\n";

   // c++20
   using Week::Friday;
   if(today == Friday) cout << "TGIF!\n";
}