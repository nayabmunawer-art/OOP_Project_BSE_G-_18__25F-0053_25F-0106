// ============================================================
//  Heist.h  -  THE LOCKER HEIST
//  CL1004 Object Oriented Programming - Semester Project
//  This header only DECLARES things (interface). The code of the
//  functions is written in Heist.cpp and the game runs from Main.cpp.
// ============================================================

#ifndef HEIST_H
#define HEIST_H
#include <iostream>
#include <string>
using namespace std;

// ============================================================
//  ENUMERATIONS
//  Enums give readable names to a fixed set of choices, so the code
//  can say "Playing" instead of a magic number like 1.
// ============================================================

// Tells us in which part of the program the player currently is
enum GameState { Menu, Playing, Won, Lost, Exit };

// Options of the main menu (values start from 1 to match what the player types)
enum MenuChoice { NewGame = 1, ViewScoreBoard, About, Rules, ExitMenu };

// Tells whether a letter belongs to Word 1 (locations) or Word 2 (characters)
enum WordRow { Word1, Word2 };

// ============================================================
//  STRUCTURES
//  Structs are used to group small related data together in one unit,
//  which improves code reusability (the same Tile or Clue can be passed
//  around easily between classes).
// ============================================================

// One slot of the Scrabble board / one tile of the rack
struct Tile
{
	char tileLetter; // the letter written on the tile
	bool filled; // true when a letter has been placed in this slot

				 // friend functions so tiles can be printed and read with << and >>
	friend ostream& operator<<(ostream& out, const Tile& tile);
	friend istream& operator >> (istream& in, Tile& tile);
};

// A Clue is a small carrier: it carries one letter and its board position
// from a Location or a Character to the Scrabble board.
struct Clue
{
	char clueLetter;
	int cluePosition; // position on the board, counted from 1
	WordRow clueRow; // which word (row) this letter belongs to
};

// Information about one place of the cottage
struct Location
{
	string locName;
	char letterClueLoc; // letter hidden at this location
	int boardPosLoc; // board position of that letter in Word 1
	WordRow locRow;
	bool locSearchFlag; // true once the detective has searched here

	friend ostream& operator<<(ostream& out, const Location& place);
	friend istream& operator >> (istream& in, Location& place);
};

// Needed so that two tiles can be compared with ==
bool operator==(const Tile& first, const Tile& second);

// ============================================================
//  EXCEPTION CLASSES
//  GameException is the parent of every error of this game. The other
//  classes only change the message so we can catch each problem separately.
// ============================================================

class GameException
{
protected:
	string message;

public:
	GameException(const string& msg = "Something went wrong in the game")
		: message(msg)
	{
	}
	virtual ~GameException() {}

	// returns the text to show to the player
	virtual string getMessage() const
	{
		return message;
	}
};

// Player typed something that is not allowed (letters instead of number, etc.)
class InvalidInputException : public GameException
{
public:
	InvalidInputException(const string& msg = "Invalid input entered")
		: GameException("Invalid Input: " + msg)
	{
	}
};

// Array index is outside of the allowed range
class InvalidIndexException : public GameException
{
public:
	InvalidIndexException(const string& msg = "Index is out of range")
		: GameException("Invalid Index: " + msg)
	{
	}
};

// Board position is outside the row
class InvalidPositionException : public GameException
{
public:
	InvalidPositionException(const string& msg = "Board position is not valid")
		: GameException("Invalid Position: " + msg)
	{
	}
};

// A letter is already placed in that slot
class SlotFilledException : public GameException
{
public:
	SlotFilledException(const string& msg = "This slot is already filled")
		: GameException("Slot Filled: " + msg)
	{
	}
};

// Rack has no more room
class RackFullException : public GameException
{
public:
	RackFullException(const string& msg = "The rack is full")
		: GameException("Rack Full: " + msg)
	{
	}
};

// Rack has nothing to remove
class RackEmptyException : public GameException
{
public:
	RackEmptyException(const string& msg = "The rack is empty")
		: GameException("Rack Empty: " + msg)
	{
	}
};

// Detective tried to form a word before all of its letters were found
class WordIncompleteException : public GameException
{
public:
	WordIncompleteException(const string& msg = "Not all letters of this word are placed yet")
		: GameException("Word Incomplete: " + msg)
	{
	}
};

// Detective typed a wrong word
class InvalidWordException : public GameException
{
public:
	InvalidWordException(const string& msg = "That is not the correct word")
		: GameException("Invalid Word: " + msg)
	{
	}
};

// A condition of the game is not satisfied (for example low credibility)
class ConditionNotMetException : public GameException
{
public:
	ConditionNotMetException(const string& msg = "Condition of the game is not met")
		: GameException("Condition Not Met: " + msg)
	{
	}
};

// Detective accused the wrong person
class WrongAccusationException : public GameException
{
public:
	WrongAccusationException(const string& msg = "That person is not the culprit")
		: GameException("Wrong Accusation: " + msg)
	{
	}
};

// A text file is missing or its content is corrupted
class FileException : public GameException
{
public:
	FileException(const string& msg = "File problem")
		: GameException("File Error: " + msg)
	{
	}
};

// ============================================================
//  TEMPLATE: DynamicArray<T>
//  A generic array whose memory is taken from the heap. It does its own
//  deep copy and cleans up in its destructor, so classes that own one
//  (Cottage, Scrabble, TileRack) do not have to repeat new/delete code.
// ============================================================

template <class T>
class DynamicArray
{
private:
	T* data; // heap memory that stores the elements
	int capacity; // number of elements

public:
	DynamicArray(int size = 0);
	DynamicArray(const DynamicArray<T>& other);
	DynamicArray<T>& operator=(const DynamicArray<T>& other);
	~DynamicArray();

	T& operator[](int index);
	const T& operator[](int index) const;
	int getCapacity() const;
};

// Allocates the array and gives every element a default value
template <class T>
DynamicArray<T>::DynamicArray(int size)
{
	if (size < 0)
	{
		size = 0;
	}
	capacity = size;
	data = nullptr;
	if (capacity > 0)
	{
		data = new T[capacity];
		for (int i = 0; i < capacity; i++)
		{
			data[i] = T();
		}
	}
}

// Copy constructor: makes a separate copy of the memory (deep copy)
template <class T>
DynamicArray<T>::DynamicArray(const DynamicArray<T>& other)
{
	capacity = other.capacity;
	data = nullptr;
	if (capacity > 0)
	{
		data = new T[capacity];
		for (int i = 0; i < capacity; i++)
		{
			data[i] = other.data[i];
		}
	}
}

// Assignment operator: frees the old memory and then copies the other array
template <class T>
DynamicArray<T>& DynamicArray<T>::operator=(const DynamicArray<T>& other)
{
	if (this != &other) // protect against a = a
	{
		T* newData = nullptr;
		if (other.capacity > 0)
		{
			newData = new T[other.capacity];
			for (int i = 0; i < other.capacity; i++)
			{
				newData[i] = other.data[i];
			}
		}
		delete[] data;
		data = newData;
		capacity = other.capacity;
	}
	return *this;
}

// Destructor releases the heap memory
template <class T>
DynamicArray<T>::~DynamicArray()
{
	delete[] data;
	data = nullptr;
}

// Element access with range checking
template <class T>
T& DynamicArray<T>::operator[](int index)
{
	if (index < 0 || index >= capacity)
	{
		throw InvalidIndexException("array index is outside the allowed range");
	}
	return data[index];
}

// Same as above for const objects
template <class T>
const T& DynamicArray<T>::operator[](int index) const
{
	if (index < 0 || index >= capacity)
	{
		throw InvalidIndexException("array index is outside the allowed range");
	}
	return data[index];
}

template <class T>
int DynamicArray<T>::getCapacity() const
{
	return capacity;
}

// ============================================================
//  CLASS: TileRack
//  The rack in which the detective keeps the letters collected so far.
//  It owns its tiles on the heap (through DynamicArray<Tile>).
// ============================================================

class TileRack
{
private:
	DynamicArray<Tile> tiles; // letters stored in the rack
	DynamicArray<int> positions; // board position of every stored letter
	int count; // how many letters are stored right now

			   // Earlier raw DMA version of the data (kept as comment, see heist.cpp)
			   // Tile* tiles;
			   // int* positions;
			   // int capacity;

public:
	TileRack(int capacity = 8);
	TileRack(const TileRack& other);
	TileRack& operator=(const TileRack& other);
	~TileRack();

	void addTile(char letter, int position);
	void removeTile(int index);
	void clearRack();
	void displayRack() const;

	int getCount() const;
	int getCapacity() const;
	bool isFull() const;
	bool isEmpty() const;
	char getLetter(int index) const;
	int getPosition(int index) const;

	string toWord() const; // letters arranged by board position
	string operator+(const TileRack& other) const; // two racks joined as one clue
};

// ============================================================
//  CLASS: Cottage
//  Holds the seven locations. Each location is a struct Location and
//  they are stored in a dynamic array (aggregation: the locations are
//  parts of the cottage).
// ============================================================

class Cottage
{
private:
	DynamicArray<Location> locations;

	// Earlier raw DMA version (kept as comment, see heist.cpp)
	// Location* locations;
	// int locationCount;

public:
	static const int LOCATION_COUNT = 7; // the cottage always has 7 places

	Cottage();
	Cottage(const Cottage& other);
	Cottage& operator=(const Cottage& other);
	~Cottage();

	void loadFromFile(const string& fileName, int columnIndex);
	Clue searchLocation(int index); // marks the place searched and gives its clue
	Clue peekClue(int index) const; // gives the clue without marking
	bool isSearched(int index) const;
	int getLocationCount() const;
	string getLocationName(int index) const;
	void displayLocations() const;
};

// ============================================================
//  CLASS: Scrabble
//  The virtual Scrabble board. It has a jagged layout: row 1 has 7 slots
//  (Word 1) and row 2 has 8 slots (Word 2). The index of a slot is its position.
// ============================================================

class Scrabble
{
private:
	DynamicArray<Tile> rowOne; // 7 slots for Word 1
	DynamicArray<Tile> rowTwo; // 8 slots for Word 2
	string targetWordOne; // correct Word 1 from clue.txt
	string targetWordTwo; // correct Word 2 from clue.txt
	string typedWord; // last word typed by the detective
	bool wordOneSolved;
	bool wordTwoSolved;

	// Earlier raw DMA version (kept as comment, see heist.cpp)
	// Tile* rowOne;
	// Tile* rowTwo;

public:
	static const int WORD1_SIZE = 7;
	static const int WORD2_SIZE = 8;

	Scrabble();
	Scrabble(const Scrabble& other);
	Scrabble& operator=(const Scrabble& other);
	~Scrabble();

	void loadWords(const string& wordOne, const string& wordTwo);
	void placeLetter(const Clue& clue);
	bool isRowComplete(WordRow row) const;
	bool isTypedWordCorrect(WordRow row) const;
	string getPlacedWord(WordRow row) const;
	void markSolved(WordRow row);
	bool isSolved(WordRow row) const;
	void displayWord(WordRow row) const;
	void display() const;

	friend ostream& operator<<(ostream& out, const Scrabble& board);
	friend istream& operator >> (istream& in, Scrabble& board);
};

// ============================================================
//  CHARACTER HIERARCHY
//
//  Character (abstract)
//    |-- Victim
//    |-- Detective
//    |-- Suspect
//          |-- BusinessRelations --- Partner, PA
//          |-- HouseHelp ----------- Cook, Guard, Servant
//          |-- CloseRelations ------ Child, PA
//
//  PA has two parents (BusinessRelations and CloseRelations) which both
//  come from Suspect. This is the diamond problem; it is solved by making
//  Suspect a VIRTUAL base so that PA gets only one copy of Suspect.
// ============================================================

class GameEngine; // forward declaration, needed for the friend class line

class Character
{
private:
	string characterName;
	string characterRole;
	string nationality;
	bool isCulprit;
	bool interviewed; // true once the detective has interviewed this person

	friend class GameEngine;
	friend ostream& operator<<(ostream& out, const Character& person);
	friend istream& operator >> (istream& in, Character& person);

public:
	Character(const string& name = "", const string& role = "", const string& nation = "");
	virtual ~Character();

	string getCharacterName() const;
	void setCharacterName(const string& name);
	string getCharacterRole() const;
	string getNationality() const;
	bool getIsCulprit() const;
	void setIsCulprit(bool value);
	bool isInterviewed() const;
	void setInterviewed(bool value);

	virtual void display(ostream& out) const = 0; // every child class must override this
	virtual int getRequiredCredibility() const; // credibility needed to interview
	virtual Clue getClue() const; // letter + position of this person
	virtual void setClue(char letter, int position);
	virtual bool isSuspectPerson() const; // false for Victim and Detective
};

// The player
class Detective : public Character
{
private:
	int credibility;
	int turns; // only stores the count, GameEngine increments it

public:
	Detective(const string& name = "Detective");
	~Detective();

	void resetForNewGame(const string& name, int startCredibility);
	int getCredibility() const;
	void reduceCredibility(int amount);
	int getTurns() const;
	void incrementTurn();

	virtual void display(ostream& out) const;
};

// The business owner who was robbed. He is interviewed but is not a suspect.
class Victim : public Character
{
private:
	WordRow clueRowChar;
	char letterClueChar;
	int boardPosChar;

public:
	Victim(const string& name, const string& role, const string& nation);
	~Victim();

	virtual void display(ostream& out) const;
	virtual int getRequiredCredibility() const;
	virtual Clue getClue() const;
	virtual void setClue(char letter, int position);
};

// Common parent of all seven suspects
class Suspect : public Character
{
public:
	Suspect(const string& name, const string& role, const string& nation);
	~Suspect();

	virtual void display(ostream& out) const;
	virtual bool isSuspectPerson() const;
};

// Virtual inheritance from Suspect solves the diamond problem of PA
class BusinessRelations : virtual public Suspect
{
public:
	BusinessRelations(const string& name, const string& role, const string& nation);
	~BusinessRelations();

	virtual void display(ostream& out) const;
};

class HouseHelp : public Suspect
{
public:
	HouseHelp(const string& name, const string& role, const string& nation);
	~HouseHelp();

	virtual void display(ostream& out) const;
};

class CloseRelations : virtual public Suspect
{
public:
	CloseRelations(const string& name, const string& role, const string& nation);
	~CloseRelations();

	virtual void display(ostream& out) const;
};

// Business partner (Partner 1 or Partner 2)
class Partner : public BusinessRelations
{
private:
	int partnerNumber;
	WordRow clueRowChar;
	char letterClueChar;
	int boardPosChar;

public:
	Partner(const string& name, const string& role, const string& nation, int number);
	~Partner();

	virtual void display(ostream& out) const;
	virtual int getRequiredCredibility() const;
	virtual Clue getClue() const;
	virtual void setClue(char letter, int position);
};

// Personal assistant: child of both BusinessRelations and CloseRelations
class PA : public BusinessRelations, public CloseRelations
{
private:
	WordRow clueRowChar;
	char letterClueChar;
	int boardPosChar;

public:
	PA(const string& name, const string& role, const string& nation);
	~PA();

	virtual void display(ostream& out) const;
	virtual int getRequiredCredibility() const;
	virtual Clue getClue() const;
	virtual void setClue(char letter, int position);
};

class Cook : public HouseHelp
{
private:
	WordRow clueRowChar;
	char letterClueChar;
	int boardPosChar;

public:
	Cook(const string& name, const string& role, const string& nation);
	~Cook();

	virtual void display(ostream& out) const;
	virtual Clue getClue() const;
	virtual void setClue(char letter, int position);
};

class Guard : public HouseHelp
{
private:
	WordRow clueRowChar;
	char letterClueChar;
	int boardPosChar;

public:
	Guard(const string& name, const string& role, const string& nation);
	~Guard();

	virtual void display(ostream& out) const;
	virtual Clue getClue() const;
	virtual void setClue(char letter, int position);
};

class Servant : public HouseHelp
{
private:
	WordRow clueRowChar;
	char letterClueChar;
	int boardPosChar;

public:
	Servant(const string& name, const string& role, const string& nation);
	~Servant();

	virtual void display(ostream& out) const;
	virtual Clue getClue() const;
	virtual void setClue(char letter, int position);
};

// Teenage child of the owner (age 15-19)
class Child : public CloseRelations
{
private:
	WordRow clueRowChar;
	char letterClueChar;
	int boardPosChar;

public:
	Child(const string& name, const string& role, const string& nation);
	~Child();

	virtual void display(ostream& out) const;
	virtual int getRequiredCredibility() const;
	virtual Clue getClue() const;
	virtual void setClue(char letter, int position);
};

// ============================================================
//  CLASS: ScoreBoard
//  Saves the result of every finished game in a text file and shows
//  the old results again.
// ============================================================

class ScoreBoard
{
private:
	string fileName;

public:
	ScoreBoard(const string& file = "scoreBoard.txt");

	void addScore(const string& detectiveName, const string& result, int credibility,
		int turnsLeft, const string& culpritRole, const string& date);
	void displayScores() const;
	string getFileName() const;
};

// ============================================================
//  CLASS: GameEngine  (Singleton)
//  Runs the whole game. Only one object of it can exist.
//  Relations:
//    Composition : GameEngine owns Detective, Cottage, Scrabble and the racks
//    Association : GameEngine uses a ScoreBoard that lives outside of it
//    Friend      : GameEngine is a friend class of Character
// ============================================================

class GameEngine
{
public:
	// fixed values used when rules.txt is missing or corrupted
	static const int DEFAULT_MAX_TURNS = 25;
	static const int DEFAULT_CREDIBILITY = 100;
	static const int DEFAULT_TURN_PENALTY = 5;
	static const int DEFAULT_WORD_PENALTY = 10;
	static const int PEOPLE_COUNT = 8; // victim + 7 suspects
	static const int SUSPECT_COUNT = 7;

private:
	static GameEngine* instance; // the one and only engine

	GameState state;
	Detective detective;
	Cottage cottage;
	Scrabble scrabble;
	TileRack locationRack; // letters found in locations (Word 1)
	TileRack personRack; // letters given by people (Word 2)
	DynamicArray<Character*> people; // victim and suspects, created with new
	Character* culprit; // points to one of the people
	string culpritRole;
	bool culpritRevealed;
	ScoreBoard* scoreBoard; // not owned by the engine (association)

	int maxTurns;
	int startCredibility;
	int wrongTurnPenalty;
	int wrongWordPenalty;
	string winCondition;
	string loseCondition;
	bool rulesFromFile;
	string endReason;

	// constructors are private so nobody else can make a GameEngine
	GameEngine();
	GameEngine(const GameEngine& other); // not defined on purpose
	GameEngine& operator=(const GameEngine& other); // not defined on purpose

													// ----- small helpers -----
	void printBanner(const string& title) const;
	void clearScreen() const;
	string readLine() const;
	int readInteger() const;
	bool readYesNo() const;
	void useTurn();
	void wrongTurn();

	// ----- data loading -----
	void loadRules();
	void readClueFile(string roles[], string wordsOne[], string wordsTwo[]);
	void loadCharacters(const string& fileName, int columnIndex);
	Character* createCharacter(const string& name, const string& role, const string& nation);
	void clearCharacters();
	void verifyWords(const string& wordOne, const string& wordTwo);
	void loadGameData();

	// ----- menus and screens -----
	void showMainMenu() const;
	void handleMainMenu(int choice);
	void showAbout() const;
	void showRules() const;
	void startNewGame();
	void showGameMenu() const;
	void handleGameMenu(int choice);
	void showStatus() const;

	// ----- game actions -----
	void visitLocation();
	void interviewPerson();
	void viewBoard() const;
	void formWord();
	void accuseSuspect();
	void quitGame();
	void checkEndConditions();
	void finishGame();

public:
	~GameEngine();

	static GameEngine& getInstance();
	static void destroyInstance();

	void setScoreBoard(ScoreBoard* board);
	void initialize();
	void step();
	GameState getState() const;
};

#endif
