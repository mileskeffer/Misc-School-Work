// implements command history, checkpoints, and command replay
// based on examples by Mikhail Nesterenko
// Modified by Miles Keffer for Lab 11

#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <utility>
#include <vector>

using std::vector; using std::string;
using std::cout; using std::cin; using std::endl;

class Memento;

// receiver and memento originator
class Document {
public:
   Document(const vector<string> &lines = {}) : lines_(lines) {}

   bool insert(int line, const string &str) {
      if (line < 1 || static_cast<std::size_t>(line - 1) > lines_.size()) {
         cout << "line number out of range" << endl;
         return false;
      }
      lines_.insert(lines_.begin() + (line - 1), str);
      return true;
   }

   bool remove(int line, string &deletedLine) {
      if (line < 1 || static_cast<std::size_t>(line) > lines_.size()) {
         cout << "line number out of range" << endl;
         return false;
      }
      auto position = lines_.begin() + (line - 1);
      deletedLine = *position;
      lines_.erase(position);
      return true;
   }

   void show() const {
      for (std::size_t i = 0; i < lines_.size(); ++i)
         cout << i + 1 << ". " << lines_[i] << endl;
   }

   std::unique_ptr<Memento> checkpoint() const;
   void rollback(const Memento &snapshot);

private:
   vector<string> lines_;
};

class Memento {
public:
   explicit Memento(const Document &doc) : state_(doc) {}

private:
   friend class Document;
   // The caretaker holds this snapshot while Document controls access to its state.
   const Document state_;
};

std::unique_ptr<Memento> Document::checkpoint() const {
   return std::make_unique<Memento>(*this);
}

void Document::rollback(const Memento &snapshot) {
   *this = snapshot.state_;
}

// abstract command and prototype
class Command {
public:
   explicit Command(Document *doc) : doc_(doc) {}
   virtual bool execute() = 0;
   virtual void unexecute() = 0;
   virtual void show() const = 0;
   virtual std::unique_ptr<Command> clone() const = 0;
   virtual ~Command() = default;

protected:
   Document *doc_;
};

class InsertCommand : public Command {
public:
   InsertCommand(Document *doc, int line, const string &str) :
      Command(doc), line_(line), str_(str) {}

   bool execute() override {return doc_->insert(line_, str_);}

   void unexecute() override {
      string deletedLine;
      doc_->remove(line_, deletedLine);
   }

   void show() const override {
      cout << "insert \"" << str_ << "\" at line " << line_;
   }

   std::unique_ptr<Command> clone() const override {
      return std::make_unique<InsertCommand>(*this);
   }

private:
   int line_;
   string str_;
};

class EraseCommand : public Command {
public:
   EraseCommand(Document *doc, int line) : Command(doc), line_(line) {}

   bool execute() override {return doc_->remove(line_, deletedLine_);}
   void unexecute() override {doc_->insert(line_, deletedLine_);}
   void show() const override {cout << "erase line " << line_;}

   std::unique_ptr<Command> clone() const override {
      // Replaying an erase captures the line's current text for its own undo.
      return std::make_unique<EraseCommand>(doc_, line_);
   }

private:
   int line_;
   string deletedLine_;
};

// command invoker and memento caretaker
class DocumentWithHistory {
public:
   DocumentWithHistory(const vector<string> &lines = {}) : doc_(lines) {}

   void insert(int line, const string &str) {
      apply(std::make_unique<InsertCommand>(&doc_, line, str));
   }

   void erase(int line) {
      apply(std::make_unique<EraseCommand>(&doc_, line));
   }

   void undo() {
      if (doneCommands_.empty()) {
         cout << "no commands to undo" << endl;
         return;
      }
      doneCommands_.back()->unexecute();
      doneCommands_.pop_back();
   }

   void checkpoint() {
      checkpoint_ = doc_.checkpoint();
      // The checkpoint becomes the new starting point for undo and redo.
      doneCommands_.clear();
   }

   void rollback() {
      if (!checkpoint_) {
         cout << "No checkpoint created" << endl;
         return;
      }
      doc_.rollback(*checkpoint_);
      // The restored document has none of the edits made after this checkpoint.
      checkpoint_.reset();
      doneCommands_.clear();
   }

   void history() const {
      for (std::size_t i = 0; i < doneCommands_.size(); ++i) {
         cout << i + 1 << ". ";
         doneCommands_[i]->show();
         cout << endl;
      }
   }

   void redo(int commandNumber) {
      if (commandNumber < 1 ||
          static_cast<std::size_t>(commandNumber) > doneCommands_.size()) {
         cout << "command number out of range" << endl;
         return;
      }
      apply(doneCommands_[commandNumber - 1]->clone());
   }

   void show() const {doc_.show();}

private:
   void apply(std::unique_ptr<Command> command) {
      doneCommands_.push_back(std::move(command));
      // Keep only edits that succeeded so every history entry can be undone.
      if (!doneCommands_.back()->execute())
         doneCommands_.pop_back();
   }

   Document doc_;
   vector<std::unique_ptr<Command>> doneCommands_;
   std::unique_ptr<Memento> checkpoint_;
};

bool readNumber(int &number) {
   if (cin >> number)
      return true;
   if (!cin.eof()) {
      cin.clear();
      cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
      cout << "enter a valid number" << endl;
   }
   return false;
}

int main() {
   DocumentWithHistory his({
      "Lorem Ipsum is simply dummy text of the printing and typesetting",
      "industry. Lorem Ipsum has been the industry's standard dummy text",
      "ever since the 1500s, when an unknown printer took a galley of",
      "type and scrambled it to make a type specimen book. It has",
      "survived five centuries."});

   while (cin) {
      his.show();
      cout << "\nEnter option (i)nsert line (e)rase line (u)ndo last command "
              "(c)heckpoint roll(b)ack\n(h)istory (r)edo command: ";

      char option;
      if (!(cin >> option))
         break;

      int number;
      string str;
      switch (option) {
      case 'i':
         cout << "line number to insert: ";
         if (readNumber(number)) {
            cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            cout << "line to insert: ";
            if (getline(cin, str))
               his.insert(number, str);
         }
         break;
      case 'e':
         cout << "line number to remove: ";
         if (readNumber(number))
            his.erase(number);
         break;
      case 'u':
         his.undo();
         break;
      case 'c':
         his.checkpoint();
         break;
      case 'b':
         his.rollback();
         break;
      case 'h':
         his.history();
         break;
      case 'r':
         cout << "command history number to redo: ";
         if (readNumber(number))
            his.redo(number);
         break;
      default:
         return 0;
      }
   }
}
