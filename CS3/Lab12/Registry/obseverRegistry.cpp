// observer pattern using a signup registry
// Mikhail Nesterenko
// 4/22/2014
// Modified by Miles Keffer for Lab 12

#include <set>
#include <map>
#include <iostream>
#include <string>

using std::cout; using std::endl;
using std::map; using std::set;
using std::string;

class Observer;

class EventRegistry{
public:
   static void registerObserver(const string &subjectName, Observer *observer);
   static void deregisterObserver(const string &subjectName, Observer *observer);
   static void removeObserver(Observer *observer);
   static void handleMessage(const string &subjectName);
private:
   // Publishers and subscribers use the same subject name to find the observer set.
   static map<string, set<Observer*>> observerMap_;
};

// initialize the static map
map<string, set<Observer*>> EventRegistry::observerMap_;


class Observer{
public:
   Observer(const string &name): name_(name) {}
   ~Observer() {EventRegistry::removeObserver(this);}
   const string &getName() const {return name_;}
   void subscribe(const string &subjectName) {
      EventRegistry::registerObserver(subjectName, this);
   }
   void unsubscribe(const string &subjectName) {
      EventRegistry::deregisterObserver(subjectName, this);
   }
   void handleMessage(const string &subjectName) const;
private:
   string name_;
};

class Subject{
public:
   Subject(const string &name): name_(name) {}
   void generateMessage() const {
      cout << name_ << " sent a message" << endl;
      EventRegistry::handleMessage(name_);
   }
private:
   const string name_;
};

void EventRegistry::registerObserver(const string &subjectName, Observer *observer) {
   if (observerMap_[subjectName].insert(observer).second)
      cout << observer->getName() << " subscribed to " << subjectName << endl;
}

void EventRegistry::deregisterObserver(const string &subjectName, Observer *observer) {
   auto entry = observerMap_.find(subjectName);
   if (entry == observerMap_.end() || entry->second.erase(observer) == 0)
      return;
   if (entry->second.empty())
      observerMap_.erase(entry);
   cout << observer->getName() << " unsubscribed from " << subjectName << endl;
}

void EventRegistry::removeObserver(Observer *observer) {
   // Remove every subscription before the observer's address becomes invalid.
   for (auto entry = observerMap_.begin(); entry != observerMap_.end();) {
      entry->second.erase(observer);
      if (entry->second.empty())
         entry = observerMap_.erase(entry);
      else
         ++entry;
   }
}

void EventRegistry::handleMessage(const string &subjectName) {
   // Publishing to a subject with no observers leaves the registry untouched.
   auto entry = observerMap_.find(subjectName);
   if (entry != observerMap_.end())
      for (auto observer : entry->second)
         observer->handleMessage(subjectName);
}

void Observer::handleMessage(const string &subjectName) const {
   cout << name_ << " received message from " << subjectName << endl;
}


int main() {
   Subject  sue("Subject Sue"),  steve("Subject Steve");
   Observer oswald("Observer Oswald"), olga("Observer Olga");


   oswald.subscribe("Subject Sue");
   oswald.subscribe("Subject Steve");
   olga.subscribe("Subject Sue");

   cout << endl;
   sue.generateMessage();
   steve.generateMessage();
   cout << endl;
   
   olga.unsubscribe("Subject Sue");
   sue.generateMessage();
   steve.generateMessage();
}
