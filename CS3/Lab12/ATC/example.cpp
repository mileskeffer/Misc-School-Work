// mediator-based air traffic control
// Mikhail Nesterenko
// 11/30/2022
// Modified by Miles Keffer for Lab 12

#include <iostream>
#include <set>
#include <vector>
#include <string>
#include <cctype>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <map>

// for timed sleep
#include <thread>
#include <chrono>


using std::cout; using std::cin; using std::endl;
using std::string;

// abstract mediator
class Controller{
public:
   virtual void join(class Flight*)=0;
   virtual void leave(class Flight*)=0;
   virtual bool broadcast() = 0;
   virtual void observe() = 0;
   virtual ~Controller() = default;
};


// concrete mediator
// tower, runway clearance
class Tower: public Controller{
public:
   Tower() = default;
   Tower(const Tower &) = delete;
   Tower &operator=(const Tower &) = delete;
   ~Tower() override;
   void join(class Flight*) override; 
   void leave(class Flight*) override;
   bool broadcast() override;
   void observe() override;
private:
   std::set<class Flight*> waiting_;
};

// Flyweight containing only the shared airline logo.
class AirlineLogo {
public:
   explicit AirlineLogo(const string &airline) : image_(airline) {
      for (char &letter : image_)
         letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
   }

   const string &image() const {return image_;}

private:
   string image_;
};

class AirlineLogoFactory {
public:
   static const AirlineLogo &get(const string &airline) {
      // The map owns the logos and keeps existing references valid as airlines are added.
      static std::map<string, AirlineLogo> logos;
      auto logo = logos.find(airline);
      if (logo == logos.end())
         logo = logos.emplace(airline, AirlineLogo(airline)).first;
      return logo->second;
   }
};

// abstract colleague
class Flight {
public:
   Flight(Controller *controller, const string &airline) :
      task_(rand() % 2 ? Task::taxiing : Task::approaching),
      status_(Status::waiting),
      flightNumber_(rand() % 1000),
      flightNo_(airline + std::to_string(flightNumber_)),
      logo_(AirlineLogoFactory::get(airline)) {
      cout << flightNo_ << " requesting "
           << (task_ == Task::taxiing ? "takeoff" : "landing") << endl;
      controller->join(this);
   }
   virtual ~Flight() = default;
   void receive(const string &msg){
      if (msg.find(flightNo_) != string::npos || msg.find("all") != string::npos){
	 if(msg.find("clear") != string::npos){
	    cout << flightNo_ << " roger that, ";
	    cout << (task_ == Task::taxiing ? "taking off" : "landing") << endl;
	    status_ = Status::cleared;
	 } else if(msg.find("status") != string::npos) {
	    cout << flightNo_
		 << (status_ == Status::waiting ? " waiting to " : " cleared to ")   
	         << (task_ == Task::taxiing ? "take off" : "land") << endl;
	 } else
	    cout << "Tower, this is " << flightNo_ << " please repeat." << endl;
      }
   }
   bool isCleared() const {return status_ == Status::cleared;}
   void proceed(){
      std::this_thread::sleep_for(std::chrono::seconds(rand()%3+1)); // wait a while    
      // Combine the shared logo with this flight's own number.
      cout << "..." << logo_.image() << flightNumber_
           << (task_ == Task::taxiing ? " takes off..." : " lands...") << endl;
   }

private:
   enum class Task {taxiing, approaching};  Task task_;
   enum class Status {waiting, cleared};    Status status_;
   int flightNumber_;
   string flightNo_;
   const AirlineLogo &logo_;
};

// concrete colleagues
class Airbus: public Flight{
public:
   Airbus(Tower *tower) : Flight(tower, chooseAirline()) {}

private:
   static const string &chooseAirline() {
      static const std::vector<string> companies =
         {"AirFrance", "KLM", "Aeroflot", "Lufthansa"};
      return companies[rand() % companies.size()];
   }
};

class Boeing: public Flight{
public:
   Boeing(Tower *tower) : Flight(tower, chooseAirline()) {}

private:
   static const string &chooseAirline() {
      static const std::vector<string> companies = {"Delta", "Alaskan", "Spirit"};
      return companies[rand() % companies.size()];
   }
};


// member functions for Tower
Tower::~Tower() {
   for (auto flight : waiting_)
      delete flight;
}

bool Tower::broadcast() {
   cout << "Tower: ";
   string msg;
   if (!getline(cin, msg))
      return false;
   if(!msg.empty())
      for(auto f: waiting_) f->receive(msg);
   return true;
}


void Tower::observe() {
   auto findCleared = [](Flight *f){return f->isCleared();};
   
   auto toProceed = std::find_if(waiting_.begin(), waiting_.end(), findCleared);
   
   while (toProceed != waiting_.end()){ // found a cleared flight
      Flight *flight = *toProceed;
      flight->proceed();
      leave(flight);
      toProceed = std::find_if(waiting_.begin(), waiting_.end(), findCleared);
      if(toProceed != waiting_.end())
	 // more than a single flight cleared
	 cout << "MAYDAY! MAYDAY! MAYDAY! " << endl; 
   }
}

void Tower::join(Flight *f) {
   waiting_.insert(f);
}

void Tower::leave(Flight *f) {
   waiting_.erase(f);
   delete f;
}

int main(){
   srand(time(nullptr));
   Tower jfk;

   new Boeing(&jfk);
   new Airbus(&jfk);
   new Boeing(&jfk);
   new Airbus(&jfk);

   while(jfk.broadcast()){
      jfk.observe();
      if(rand() % 2){
	 if (rand() % 2)
	    new Boeing(&jfk);
	 else
	    new Airbus(&jfk);
      }
   }
}
