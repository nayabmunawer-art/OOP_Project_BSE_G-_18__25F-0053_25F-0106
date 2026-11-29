// ============================================================
//  Heist.cpp  -  THE LOCKER HEIST
//  Implementation (definitions) of everything declared in Heist.h
// ============================================================

#define _CRT_SECURE_NO_WARNINGS // lets Visual Studio accept localtime()
#include "Heist.h"
#include <fstream>
#include <cstdlib>
#include <ctime>

// ============================================================
//  SMALL HELPER FUNCTIONS (only used inside this file)
//  We write our own helpers instead of using STL algorithms.
// ============================================================

// true if the character is a space, tab or line ending
static bool isWhiteChar(char c)
{
	return (c == ' ' || c == '\t' || c == '\r' || c == '\n');
}

// removes spaces from both ends of a text
static string trimText(const string& text)
{
	int start = 0;
	int end = (int)text.length() - 1;
	while (start <= end && isWhiteChar(text[start]))
	{
		start++;
	}
	while (end >= start && isWhiteChar(text[end]))
	{
		end--;
	}
	return text.substr(start, end - start + 1);
}

// converts one letter to capital
static char toUpperChar(char c)
{
	if (c >= 'a' && c <= 'z')
	{
		return (char)(c - 'a' + 'A');
	}
	return c;
}

// converts a whole text to capital letters
static string toUpperText(const string& text)
{
	string result = text;
	for (int i = 0; i < (int)result.length(); i++)
	{
		result[i] = toUpperChar(result[i]);
	}
	return result;
}

// changes every underscore into a space (Bedroom_1 -> Bedroom 1)
static string underscoreToSpace(const string& text)
{
	string result = text;
	for (int i = 0; i < (int)result.length(); i++)
	{
		if (result[i] == '_')
		{
			result[i] = ' ';
		}
	}
	return result;
}

// changes every space into an underscore (Partner 1 -> Partner_1)
static string spaceToUnderscore(const string& text)
{
	string result = text;
	for (int i = 0; i < (int)result.length(); i++)
	{
		if (result[i] == ' ')
		{
			result[i] = '_';
		}
	}
	return result;
}

// turns a whole number into text (used for messages)
static string intToText(int number)
{
	if (number == 0)
	{
		return "0";
	}
	bool negative = (number < 0);
	if (negative)
	{
		number = -number;
	}
	string digits = "";
	while (number > 0)
	{
		digits = (char)('0' + number % 10) + digits;
		number = number / 10;
	}
	if (negative)
	{
		digits = "-" + digits;
	}
	return digits;
}

// number 0-99 as two digits, 5 becomes "05"
static string twoDigits(int number)
{
	if (number < 0)
	{
		number = 0;
	}
	if (number > 99)
	{
		number = 99;
	}
	string result = "";
	result += (char)('0' + number / 10);
	result += (char)('0' + number % 10);
	return result;
}

// converts text to a number, returns false if the text is not a number
static bool stringToInt(const string& text, int& value)
{
	if (text.length() == 0)
	{
		return false;
	}
	int i = 0;
	bool negative = false;
	if (text[0] == '-')
	{
		negative = true;
		i = 1;
		if (text.length() == 1)
		{
			return false;
		}
	}
	int result = 0;
	for (; i < (int)text.length(); i++)
	{
		if (text[i] < '0' || text[i] > '9')
		{
			return false;
		}
		result = result * 10 + (text[i] - '0');
		if (result > 100000) // stops very big numbers
		{
			return false;
		}
	}
	value = negative ? -result : result;
	return true;
}

// adds spaces at the end so columns of a table line up
static string padRight(const string& text, int width)
{
	string result = text;
	while ((int)result.length() < width)
	{
		result += ' ';
	}
	return result;
}

// Splits a line of a data file at the '|' sign.
// The pieces are stored in parts[]; the function returns how many pieces were found.
static int splitLine(const string& rawLine, string parts[], int maxParts)
{
	string line = trimText(rawLine);

	// the manual shows lines like "| a | b |", so remove the outer bars if present
	if (line.length() > 0 && line[0] == '|')
	{
		line = line.substr(1);
	}
	if (line.length() > 0 && line[line.length() - 1] == '|')
	{
		line = line.substr(0, line.length() - 1);
	}

	int count = 0;
	string current = "";
	for (int i = 0; i < (int)line.length(); i++)
	{
		if (line[i] == '|')
		{
			if (count < maxParts)
			{
				parts[count] = trimText(current);
			}
			count++;
			current = "";
		}
		else
		{
			current += line[i];
		}
	}
	if (count < maxParts)
	{
		parts[count] = trimText(current);
	}
	count++;
	return count;
}

// today's date as dd-mm-yy, written in the score board
static string getTodayDate()
{
	time_t now = time(0);
	tm* local = localtime(&now);
	return twoDigits(local->tm_mday) + "-" + twoDigits(local->tm_mon + 1) + "-" + twoDigits(local->tm_year % 100);
}

// ============================================================
//  TILE and LOCATION operators
// ============================================================

// Two tiles are equal when they carry the same letter
bool operator==(const Tile& first, const Tile& second)
{
	return first.tileLetter == second.tileLetter;
}

// Prints a tile like [A], or [ ] when the slot is empty
ostream& operator<<(ostream& out, const Tile& tile)
{
	if (tile.filled)
	{
		out << "[" << tile.tileLetter << "]";
	}
	else
	{
		out << "[ ]";
	}
	return out;
}

// Reads one letter into a tile
istream& operator >> (istream& in, Tile& tile)
{
	in >> tile.tileLetter;
	tile.filled = true;
	return in;
}

// Prints the name of a location with its search status
ostream& operator<<(ostream& out, const Location& place)
{
	out << place.locName;
	if (place.locSearchFlag)
	{
		out << " - Searched";
	}
	else
	{
		out << " - NOT Searched";
	}
	return out;
}

// Reads the name of a location (a full line, spaces allowed)
istream& operator >> (istream& in, Location& place)
{
	string line;
	getline(in, line);
	place.locName = trimText(line);
	return in;
}

// ============================================================
//  TILERACK
// ============================================================

// Makes an empty rack that can hold 'capacity' letters
TileRack::TileRack(int capacity) : tiles(capacity), positions(capacity), count(0)
{
}

// Copy constructor: DynamicArray makes deep copies of both arrays
TileRack::TileRack(const TileRack& other) : tiles(other.tiles), positions(other.positions), count(other.count)
{
}

// Assignment operator: copies everything from the other rack
TileRack& TileRack::operator=(const TileRack& other)
{
	if (this != &other)
	{
		tiles = other.tiles;
		positions = other.positions;
		count = other.count;
	}
	return *this;
}

// Nothing to do by hand, the DynamicArray members free their own memory
TileRack::~TileRack()
{
}

// Stores a letter and its board position in the rack
void TileRack::addTile(char letter, int position)
{
	if (isFull())
	{
		throw RackFullException("no space left for the letter " + string(1, letter));
	}
	tiles[count].tileLetter = letter;
	tiles[count].filled = true;
	positions[count] = position;
	count++;
}

// Removes the letter at the given index and shifts the others to the left
void TileRack::removeTile(int index)
{
	if (isEmpty())
	{
		throw RackEmptyException("there is no letter to remove");
	}
	if (index < 0 || index >= count)
	{
		throw InvalidIndexException("no letter at that place in the rack");
	}
	for (int i = index; i < count - 1; i++)
	{
		tiles[i] = tiles[i + 1];
		positions[i] = positions[i + 1];
	}
	count--;
	tiles[count].tileLetter = ' ';
	tiles[count].filled = false;
	positions[count] = 0;
}

// Takes every letter out of the rack
void TileRack::clearRack()
{
	while (!isEmpty())
	{
		removeTile(count - 1);
	}
}

// Shows the letters with their positions
void TileRack::displayRack() const
{
	if (isEmpty())
	{
		cout << "(empty)" << endl;
		return;
	}
	for (int i = 0; i < count; i++)
	{
		cout << "[" << tiles[i].tileLetter << " at " << positions[i] << "] ";
	}
	cout << endl;
}

int TileRack::getCount() const
{
	return count;
}

int TileRack::getCapacity() const
{
	return tiles.getCapacity();
}

bool TileRack::isFull() const
{
	return count >= tiles.getCapacity();
}

bool TileRack::isEmpty() const
{
	return count == 0;
}

char TileRack::getLetter(int index) const
{
	if (index < 0 || index >= count)
	{
		throw InvalidIndexException("no letter at that place in the rack");
	}
	return tiles[index].tileLetter;
}

int TileRack::getPosition(int index) const
{
	if (index < 0 || index >= count)
	{
		throw InvalidIndexException("no letter at that place in the rack");
	}
	return positions[index];
}

// Arranges the stored letters by their board position and returns them as text
string TileRack::toWord() const
{
	string word = "";
	for (int p = 1; p <= tiles.getCapacity(); p++)
	{
		for (int i = 0; i < count; i++)
		{
			if (positions[i] == p)
			{
				word += tiles[i].tileLetter;
			}
		}
	}
	return word;
}

// Joins the word of this rack and the word of the other rack with a space.
// The result is the single clue that points to the culprit.
string TileRack::operator+(const TileRack& other) const
{
	return toWord() + " " + other.toWord();
}

/* ---- Earlier raw DMA logic of TileRack (kept as comment after moving to DynamicArray<T>) ----

TileRack::TileRack(int capacity)
{
this->capacity = capacity;
count = 0;
tiles = new Tile[capacity];
positions = new int[capacity];
for (int i = 0; i < capacity; i++)
{
tiles[i].tileLetter = ' ';
tiles[i].filled = false;
positions[i] = 0;
}
}

TileRack::TileRack(const TileRack& other)
{
capacity = other.capacity;
count = other.count;
tiles = new Tile[capacity];
positions = new int[capacity];
for (int i = 0; i < capacity; i++)
{
tiles[i] = other.tiles[i];
positions[i] = other.positions[i];
}
}

TileRack& TileRack::operator=(const TileRack& other)
{
if (this != &other)
{
delete[] tiles;
delete[] positions;
capacity = other.capacity;
count = other.count;
tiles = new Tile[capacity];
positions = new int[capacity];
for (int i = 0; i < capacity; i++)
{
tiles[i] = other.tiles[i];
positions[i] = other.positions[i];
}
}
return *this;
}

TileRack::~TileRack()
{
delete[] tiles;
delete[] positions;
}
------------------------------------------------------------------------------------------ */

// ============================================================
//  COTTAGE
// ============================================================

// Creates the dynamic array for the 7 locations
Cottage::Cottage() : locations(LOCATION_COUNT)
{
}

// Copy constructor: a deep copy of the location array
Cottage::Cottage(const Cottage& other) : locations(other.locations)
{
}

// Assignment operator: deep copy as well
Cottage& Cottage::operator=(const Cottage& other)
{
	if (this != &other)
	{
		locations = other.locations;
	}
	return *this;
}

// The DynamicArray member releases the memory by itself
Cottage::~Cottage()
{
}

// Reads locations.txt. 'columnIndex' tells which suspect's letter column to use
// (0 = Cook, 1 = Guard, 2 = Servant, 3 = Partner 1, 4 = Partner 2, 5 = PA, 6 = Child).
void Cottage::loadFromFile(const string& fileName, int columnIndex)
{
	ifstream file(fileName.c_str());
	if (!file)
	{
		throw FileException(fileName + " was not found");
	}

	string line;
	string parts[9];
	int loaded = 0;
	bool headerSkipped = false;

	while (getline(file, line))
	{
		line = trimText(line);
		if (line.length() == 0)
		{
			continue;
		}
		if (!headerSkipped) // only first line has the column names
		{
			headerSkipped = true;
			continue;
		}
		if (loaded >= LOCATION_COUNT)
		{
			throw FileException(fileName + " has more than 7 locations");
		}
		if (splitLine(line, parts, 9) != 9)
		{
			throw FileException(fileName + " is corrupted (wrong number of columns)");
		}
		int position = 0;
		if (!stringToInt(parts[1], position) || parts[2 + columnIndex].length() != 1)
		{
			throw FileException(fileName + " is corrupted (bad position or letter)");
		}
		locations[loaded].locName = underscoreToSpace(parts[0]);
		locations[loaded].letterClueLoc = toUpperChar(parts[2 + columnIndex][0]);
		locations[loaded].boardPosLoc = position;
		locations[loaded].locRow = Word1;
		locations[loaded].locSearchFlag = false;
		loaded++;
	}

	if (loaded != LOCATION_COUNT)
	{
		throw FileException(fileName + " must contain exactly 7 locations");
	}
}

// Marks the location as searched and returns its letter as a Clue
Clue Cottage::searchLocation(int index)
{
	Clue clue = peekClue(index);
	locations[index].locSearchFlag = true;
	return clue;
}

// Returns the clue of a location without changing anything
Clue Cottage::peekClue(int index) const
{
	Clue clue;
	clue.clueLetter = locations[index].letterClueLoc;
	clue.cluePosition = locations[index].boardPosLoc;
	clue.clueRow = locations[index].locRow;
	return clue;
}

// Tells if the detective already searched this location
bool Cottage::isSearched(int index) const
{
	return locations[index].locSearchFlag;
}

int Cottage::getLocationCount() const
{
	return locations.getCapacity();
}

string Cottage::getLocationName(int index) const
{
	return locations[index].locName;
}

// Shows all locations as a numbered list
void Cottage::displayLocations() const
{
	for (int i = 0; i < locations.getCapacity(); i++)
	{
		cout << "[" << (i + 1) << "] " << locations[i] << endl;
	}
}

/* ---- Earlier raw DMA logic of Cottage (kept as comment after moving to DynamicArray<T>) ----

Cottage::Cottage()
{
locationCount = 7;
locations = new Location[locationCount];
}

Cottage::Cottage(const Cottage& other)
{
locationCount = other.locationCount;
locations = new Location[locationCount];
for (int i = 0; i < locationCount; i++)
{
locations[i] = other.locations[i];
}
}

Cottage& Cottage::operator=(const Cottage& other)
{
if (this != &other)
{
delete[] locations;
locationCount = other.locationCount;
locations = new Location[locationCount];
for (int i = 0; i < locationCount; i++)
{
locations[i] = other.locations[i];
}
}
return *this;
}

Cottage::~Cottage()
{
delete[] locations;
}
------------------------------------------------------------------------------------------ */

// ============================================================
//  SCRABBLE
// ============================================================

// Creates the two rows of the board, all slots empty
Scrabble::Scrabble() : rowOne(WORD1_SIZE), rowTwo(WORD2_SIZE), targetWordOne(""), targetWordTwo(""),
typedWord(""), wordOneSolved(false), wordTwoSolved(false)
{
}

// Copy constructor: both rows are copied deeply by DynamicArray
Scrabble::Scrabble(const Scrabble& other) : rowOne(other.rowOne), rowTwo(other.rowTwo),
targetWordOne(other.targetWordOne), targetWordTwo(other.targetWordTwo),
typedWord(other.typedWord), wordOneSolved(other.wordOneSolved), wordTwoSolved(other.wordTwoSolved)
{
}

// Assignment operator
Scrabble& Scrabble::operator=(const Scrabble& other)
{
	if (this != &other)
	{
		rowOne = other.rowOne;
		rowTwo = other.rowTwo;
		targetWordOne = other.targetWordOne;
		targetWordTwo = other.targetWordTwo;
		typedWord = other.typedWord;
		wordOneSolved = other.wordOneSolved;
		wordTwoSolved = other.wordTwoSolved;
	}
	return *this;
}

Scrabble::~Scrabble()
{
}

// Stores the two correct words that were read from clue.txt
void Scrabble::loadWords(const string& wordOne, const string& wordTwo)
{
	if ((int)wordOne.length() != WORD1_SIZE || (int)wordTwo.length() != WORD2_SIZE)
	{
		throw FileException("Word_1 must have 7 letters and Word_2 must have 8 letters");
	}
	targetWordOne = toUpperText(wordOne);
	targetWordTwo = toUpperText(wordTwo);
}

// Puts the letter of a clue at its position on the board
void Scrabble::placeLetter(const Clue& clue)
{
	DynamicArray<Tile>& row = (clue.clueRow == Word1) ? rowOne : rowTwo;
	int size = row.getCapacity();

	// positions are counted from 1, the array index is position - 1
	if (clue.cluePosition < 1 || clue.cluePosition > size)
	{
		throw InvalidPositionException("position " + intToText(clue.cluePosition) +
			" does not exist in this row");
	}
	if (row[clue.cluePosition - 1].filled)
	{
		throw SlotFilledException("position " + intToText(clue.cluePosition) + " already has a letter");
	}
	row[clue.cluePosition - 1].tileLetter = clue.clueLetter;
	row[clue.cluePosition - 1].filled = true;
}

// A row is complete when every slot has a letter
bool Scrabble::isRowComplete(WordRow row) const
{
	const DynamicArray<Tile>& slots = (row == Word1) ? rowOne : rowTwo;
	for (int i = 0; i < slots.getCapacity(); i++)
	{
		if (!slots[i].filled)
		{
			return false;
		}
	}
	return true;
}

// Compares the typed word with the tiles on the board and with the word of clue.txt.
// Tiles are compared with the overloaded == operator.
bool Scrabble::isTypedWordCorrect(WordRow row) const
{
	const DynamicArray<Tile>& slots = (row == Word1) ? rowOne : rowTwo;
	const string& target = (row == Word1) ? targetWordOne : targetWordTwo;

	if (typedWord.length() != target.length())
	{
		return false;
	}
	for (int i = 0; i < (int)target.length(); i++)
	{
		Tile typedTile;
		typedTile.tileLetter = typedWord[i];
		typedTile.filled = true;

		Tile expectedTile;
		expectedTile.tileLetter = target[i];
		expectedTile.filled = true;

		if (!(typedTile == expectedTile) || !(typedTile == slots[i]))
		{
			return false;
		}
	}
	return true;
}

// Returns the letters placed in a row as text
string Scrabble::getPlacedWord(WordRow row) const
{
	const DynamicArray<Tile>& slots = (row == Word1) ? rowOne : rowTwo;
	string word = "";
	for (int i = 0; i < slots.getCapacity(); i++)
	{
		word += slots[i].filled ? slots[i].tileLetter : '_';
	}
	return word;
}

void Scrabble::markSolved(WordRow row)
{
	if (row == Word1)
	{
		wordOneSolved = true;
	}
	else
	{
		wordTwoSolved = true;
	}
}

bool Scrabble::isSolved(WordRow row) const
{
	return (row == Word1) ? wordOneSolved : wordTwoSolved;
}

// Prints one row of the board
void Scrabble::displayWord(WordRow row) const
{
	const DynamicArray<Tile>& slots = (row == Word1) ? rowOne : rowTwo;
	cout << (row == Word1 ? " Word 1: " : " Word 2: ");
	for (int i = 0; i < slots.getCapacity(); i++)
	{
		cout << slots[i] << " ";
	}
	if (isSolved(row))
	{
		cout << " SOLVED";
	}
	else if (isRowComplete(row))
	{
		cout << " COMPLETE";
	}
	cout << endl;
}

// Prints the whole board
void Scrabble::display() const
{
	cout << "Scrabble:" << endl;
	displayWord(Word1);
	displayWord(Word2);
}

// Insertion operator: prints the board
ostream& operator<<(ostream& out, const Scrabble& board)
{
	board.display();
	return out;
}

// Extraction operator: reads the word typed by the detective and stores it in capitals
istream& operator >> (istream& in, Scrabble& board)
{
	string line;
	getline(in, line);
	board.typedWord = toUpperText(trimText(line));
	return in;
}

/* ---- Earlier raw DMA logic of Scrabble (kept as comment after moving to DynamicArray<T>) ----

Scrabble::Scrabble()
{
rowOne = new Tile[7];
rowTwo = new Tile[8];
for (int i = 0; i < 7; i++) { rowOne[i].tileLetter = ' '; rowOne[i].filled = false; }
for (int i = 0; i < 8; i++) { rowTwo[i].tileLetter = ' '; rowTwo[i].filled = false; }
}

Scrabble::Scrabble(const Scrabble& other)
{
rowOne = new Tile[7];
rowTwo = new Tile[8];
for (int i = 0; i < 7; i++) { rowOne[i] = other.rowOne[i]; }
for (int i = 0; i < 8; i++) { rowTwo[i] = other.rowTwo[i]; }
targetWordOne = other.targetWordOne;
targetWordTwo = other.targetWordTwo;
}

Scrabble& Scrabble::operator=(const Scrabble& other)
{
if (this != &other)
{
delete[] rowOne;
delete[] rowTwo;
rowOne = new Tile[7];
rowTwo = new Tile[8];
for (int i = 0; i < 7; i++) { rowOne[i] = other.rowOne[i]; }
for (int i = 0; i < 8; i++) { rowTwo[i] = other.rowTwo[i]; }
targetWordOne = other.targetWordOne;
targetWordTwo = other.targetWordTwo;
}
return *this;
}

Scrabble::~Scrabble()
{
delete[] rowOne;
delete[] rowTwo;
}
------------------------------------------------------------------------------------------ */

// ============================================================
//  CHARACTER  (abstract base class)
// ============================================================

Character::Character(const string& name, const string& role, const string& nation)
	: characterName(name), characterRole(role), nationality(nation), isCulprit(false), interviewed(false)
{
}

// Virtual destructor, so deleting a Character* also runs the destructor of the real child class
Character::~Character()
{
}

string Character::getCharacterName() const
{
	return characterName;
}

void Character::setCharacterName(const string& name)
{
	characterName = name;
}

string Character::getCharacterRole() const
{
	return characterRole;
}

string Character::getNationality() const
{
	return nationality;
}

bool Character::getIsCulprit() const
{
	return isCulprit;
}

void Character::setIsCulprit(bool value)
{
	isCulprit = value;
}

bool Character::isInterviewed() const
{
	return interviewed;
}

void Character::setInterviewed(bool value)
{
	interviewed = value;
}

// The common part of display. It is pure virtual in the header, but a body
// is still written so the child classes can call Character::display(out) first.
void Character::display(ostream& out) const
{
	out << characterName << " (" << characterRole << ", " << nationality << ")";
}

// By default nobody needs credibility, child classes change this
int Character::getRequiredCredibility() const
{
	return 0;
}

// Default clue: no letter. Victim and suspects give their own letter.
Clue Character::getClue() const
{
	Clue empty;
	empty.clueLetter = '-';
	empty.cluePosition = 0;
	empty.clueRow = Word2;
	return empty;
}

// Default does nothing, child classes store the letter
void Character::setClue(char letter, int position)
{
	(void)letter;
	(void)position;
}

// Only suspects return true (decided by polymorphism, no type checking)
bool Character::isSuspectPerson() const
{
	return false;
}

// Insertion operator: uses the virtual display function, so the right child version runs
ostream& operator<<(ostream& out, const Character& person)
{
	person.display(out);
	return out;
}

// Extraction operator: reads a full line as the name of the character
istream& operator >> (istream& in, Character& person)
{
	string line;
	getline(in, line);
	person.characterName = trimText(line);
	return in;
}

// ============================================================
//  DETECTIVE
// ============================================================

Detective::Detective(const string& name)
	: Character(name, "Detective", "-"), credibility(100), turns(0)
{
}

Detective::~Detective()
{
}

// Prepares the detective for a fresh game
void Detective::resetForNewGame(const string& name, int startCredibility)
{
	setCharacterName(name);
	credibility = startCredibility;
	turns = 0;
}

int Detective::getCredibility() const
{
	return credibility;
}

// Credibility never goes below zero
void Detective::reduceCredibility(int amount)
{
	credibility = credibility - amount;
	if (credibility < 0)
	{
		credibility = 0;
	}
}

int Detective::getTurns() const
{
	return turns;
}

void Detective::incrementTurn()
{
	turns++;
}

void Detective::display(ostream& out) const
{
	Character::display(out);
	out << " | Credibility: " << credibility << " | Turns used: " << turns;
}

// ============================================================
//  VICTIM
// ============================================================

Victim::Victim(const string& name, const string& role, const string& nation)
	: Character(name, role, nation), clueRowChar(Word2), letterClueChar('-'), boardPosChar(0)
{
}

Victim::~Victim()
{
}

void Victim::display(ostream& out) const
{
	Character::display(out);
	out << " [Business Owner, the victim]";
}

// The victim speaks only to a detective who is still very credible
int Victim::getRequiredCredibility() const
{
	return 80;
}

Clue Victim::getClue() const
{
	Clue clue;
	clue.clueLetter = letterClueChar;
	clue.cluePosition = boardPosChar;
	clue.clueRow = clueRowChar;
	return clue;
}

void Victim::setClue(char letter, int position)
{
	letterClueChar = letter;
	boardPosChar = position;
	clueRowChar = Word2;
}

// ============================================================
//  SUSPECT and its three groups
// ============================================================

Suspect::Suspect(const string& name, const string& role, const string& nation)
	: Character(name, role, nation)
{
}

Suspect::~Suspect()
{
}

void Suspect::display(ostream& out) const
{
	Character::display(out);
	out << " - Suspect";
}

bool Suspect::isSuspectPerson() const
{
	return true;
}

BusinessRelations::BusinessRelations(const string& name, const string& role, const string& nation)
	: Suspect(name, role, nation)
{
}

BusinessRelations::~BusinessRelations()
{
}

void BusinessRelations::display(ostream& out) const
{
	Suspect::display(out);
	out << " [Business Relation]";
}

HouseHelp::HouseHelp(const string& name, const string& role, const string& nation)
	: Suspect(name, role, nation)
{
}

HouseHelp::~HouseHelp()
{
}

void HouseHelp::display(ostream& out) const
{
	Suspect::display(out);
	out << " [House Help]";
}

CloseRelations::CloseRelations(const string& name, const string& role, const string& nation)
	: Suspect(name, role, nation)
{
}

CloseRelations::~CloseRelations()
{
}

void CloseRelations::display(ostream& out) const
{
	Suspect::display(out);
	out << " [Close Relation]";
}

// ============================================================
//  PARTNER
// ============================================================

// Because Suspect is a virtual base, the most derived class (Partner) has to
// construct it directly.
Partner::Partner(const string& name, const string& role, const string& nation, int number)
	: Suspect(name, role, nation), BusinessRelations(name, role, nation),
	partnerNumber(number), clueRowChar(Word2), letterClueChar('-'), boardPosChar(0)
{
}

Partner::~Partner()
{
}

void Partner::display(ostream& out) const
{
	BusinessRelations::display(out);
	out << " [Partner " << partnerNumber << "]";
}

int Partner::getRequiredCredibility() const
{
	return 50;
}

Clue Partner::getClue() const
{
	Clue clue;
	clue.clueLetter = letterClueChar;
	clue.cluePosition = boardPosChar;
	clue.clueRow = clueRowChar;
	return clue;
}

void Partner::setClue(char letter, int position)
{
	letterClueChar = letter;
	boardPosChar = position;
	clueRowChar = Word2;
}

// ============================================================
//  PA  (diamond problem: BusinessRelations + CloseRelations)
// ============================================================

PA::PA(const string& name, const string& role, const string& nation)
	: Suspect(name, role, nation), BusinessRelations(name, role, nation),
	CloseRelations(name, role, nation),
	clueRowChar(Word2), letterClueChar('-'), boardPosChar(0)
{
}

PA::~PA()
{
}

// Both parents override display, so PA must override it too to remove the ambiguity.
// Suspect::display is called once directly, so the common text is not printed twice.
void PA::display(ostream& out) const
{
	Suspect::display(out);
	out << " [Business Relation and Close Relation, right hand of the owner]";
}

int PA::getRequiredCredibility() const
{
	return 35;
}

Clue PA::getClue() const
{
	Clue clue;
	clue.clueLetter = letterClueChar;
	clue.cluePosition = boardPosChar;
	clue.clueRow = clueRowChar;
	return clue;
}

void PA::setClue(char letter, int position)
{
	letterClueChar = letter;
	boardPosChar = position;
	clueRowChar = Word2;
}

// ============================================================
//  COOK, GUARD, SERVANT (house help can be interviewed at any time)
// ============================================================

Cook::Cook(const string& name, const string& role, const string& nation)
	: HouseHelp(name, role, nation), clueRowChar(Word2), letterClueChar('-'), boardPosChar(0)
{
}

Cook::~Cook()
{
}

void Cook::display(ostream& out) const
{
	HouseHelp::display(out);
	out << " [Cook]";
}

Clue Cook::getClue() const
{
	Clue clue;
	clue.clueLetter = letterClueChar;
	clue.cluePosition = boardPosChar;
	clue.clueRow = clueRowChar;
	return clue;
}

void Cook::setClue(char letter, int position)
{
	letterClueChar = letter;
	boardPosChar = position;
	clueRowChar = Word2;
}

Guard::Guard(const string& name, const string& role, const string& nation)
	: HouseHelp(name, role, nation), clueRowChar(Word2), letterClueChar('-'), boardPosChar(0)
{
}

Guard::~Guard()
{
}

void Guard::display(ostream& out) const
{
	HouseHelp::display(out);
	out << " [Guard]";
}

Clue Guard::getClue() const
{
	Clue clue;
	clue.clueLetter = letterClueChar;
	clue.cluePosition = boardPosChar;
	clue.clueRow = clueRowChar;
	return clue;
}

void Guard::setClue(char letter, int position)
{
	letterClueChar = letter;
	boardPosChar = position;
	clueRowChar = Word2;
}

Servant::Servant(const string& name, const string& role, const string& nation)
	: HouseHelp(name, role, nation), clueRowChar(Word2), letterClueChar('-'), boardPosChar(0)
{
}

Servant::~Servant()
{
}

void Servant::display(ostream& out) const
{
	HouseHelp::display(out);
	out << " [Servant]";
}

Clue Servant::getClue() const
{
	Clue clue;
	clue.clueLetter = letterClueChar;
	clue.cluePosition = boardPosChar;
	clue.clueRow = clueRowChar;
	return clue;
}

void Servant::setClue(char letter, int position)
{
	letterClueChar = letter;
	boardPosChar = position;
	clueRowChar = Word2;
}

// ============================================================
//  CHILD
// ============================================================

Child::Child(const string& name, const string& role, const string& nation)
	: Suspect(name, role, nation), CloseRelations(name, role, nation),
	clueRowChar(Word2), letterClueChar('-'), boardPosChar(0)
{
}

Child::~Child()
{
}

void Child::display(ostream& out) const
{
	CloseRelations::display(out);
	out << " [Owner's teenage child]";
}

// The panicked child talks only if the detective still looks credible
int Child::getRequiredCredibility() const
{
	return 75;
}

Clue Child::getClue() const
{
	Clue clue;
	clue.clueLetter = letterClueChar;
	clue.cluePosition = boardPosChar;
	clue.clueRow = clueRowChar;
	return clue;
}

void Child::setClue(char letter, int position)
{
	letterClueChar = letter;
	boardPosChar = position;
	clueRowChar = Word2;
}

// ============================================================
//  SCOREBOARD
// ============================================================

ScoreBoard::ScoreBoard(const string& file) : fileName(file)
{
}

string ScoreBoard::getFileName() const
{
	return fileName;
}

// Adds one line at the end of the score file. If the file does not exist yet,
// the heading line is written first.
void ScoreBoard::addScore(const string& detectiveName, const string& result, int credibility,
	int turnsLeft, const string& culpritRole, const string& date)
{
	bool fileExists = false;
	{
		ifstream check(fileName.c_str());
		fileExists = check.good();
	}

	ofstream file(fileName.c_str(), ios::app);
	if (!file)
	{
		throw FileException("could not write to " + fileName);
	}
	if (!fileExists)
	{
		file << "Detective|Result|Credibility|Turns_Left|Culprit|Date" << endl;
	}
	file << detectiveName << "|" << result << "|" << credibility << "|"
		<< twoDigits(turnsLeft) << "|" << spaceToUnderscore(culpritRole) << "|" << date << endl;
}

// Reads the score file and prints it as a table
void ScoreBoard::displayScores() const
{
	ifstream file(fileName.c_str());
	if (!file)
	{
		throw FileException(fileName + " was not found");
	}

	string line;
	string parts[6];
	bool headerSeen = false;
	int rows = 0;

	cout << endl;
	cout << "==================== LEADER / SCORE BOARD ====================" << endl;

	while (getline(file, line))
	{
		line = trimText(line);
		if (line.length() == 0)
		{
			continue;
		}
		if (splitLine(line, parts, 6) != 6)
		{
			throw FileException(fileName + " is corrupted (a line does not have 6 columns)");
		}
		if (!headerSeen)
		{
			if (parts[0] != "Detective")
			{
				throw FileException(fileName + " is corrupted (heading line is missing)");
			}
			headerSeen = true;
			cout << padRight(parts[0], 16) << padRight(parts[1], 8) << padRight(parts[2], 13)
				<< padRight(parts[3], 12) << padRight(parts[4], 12) << parts[5] << endl;
			cout << "--------------------------------------------------------------" << endl;
			continue;
		}
		cout << padRight(parts[0], 16) << padRight(parts[1], 8) << padRight(parts[2], 13)
			<< padRight(parts[3], 12) << padRight(parts[4], 12) << parts[5] << endl;
		rows++;
	}

	if (!headerSeen)
	{
		throw FileException(fileName + " is empty or corrupted");
	}
	if (rows == 0)
	{
		cout << "No games have been played yet." << endl;
	}
	cout << "==============================================================" << endl;
}

// ============================================================
//  GAME ENGINE  (Singleton)
// ============================================================

// the single engine object, empty until getInstance() is called first time
GameEngine* GameEngine::instance = nullptr;

// Private constructor: sets default rules and empty game objects
GameEngine::GameEngine()
	: state(Menu), detective("Detective"), cottage(), scrabble(),
	locationRack(Scrabble::WORD1_SIZE), personRack(Scrabble::WORD2_SIZE),
	people(PEOPLE_COUNT), culprit(nullptr), culpritRole(""), culpritRevealed(false),
	scoreBoard(nullptr), maxTurns(DEFAULT_MAX_TURNS), startCredibility(DEFAULT_CREDIBILITY),
	wrongTurnPenalty(DEFAULT_TURN_PENALTY), wrongWordPenalty(DEFAULT_WORD_PENALTY),
	winCondition("Accuse Correct Culprit"), loseCondition("Credibility Zero Or Turns Exhausted"),
	rulesFromFile(false), endReason("")
{
}

// Destructor: frees all characters that were created with new
GameEngine::~GameEngine()
{
	clearCharacters();
}

// Creates the engine the first time and returns the same one every time after that
GameEngine& GameEngine::getInstance()
{
	if (instance == nullptr)
	{
		instance = new GameEngine();
	}
	return *instance;
}

// Deletes the engine (called once at the end of main)
void GameEngine::destroyInstance()
{
	delete instance;
	instance = nullptr;
}

void GameEngine::setScoreBoard(ScoreBoard* board)
{
	scoreBoard = board;
}

GameState GameEngine::getState() const
{
	return state;
}

// ----------------------------------------------------------------
//  small helpers
// ----------------------------------------------------------------

// Prints a heading inside a border
void GameEngine::printBanner(const string& title) const
{
	cout << endl;
	cout << "==================================================" << endl;
	cout << "   " << title << endl;
	cout << "==================================================" << endl;
}

// Clears the console window
void GameEngine::clearScreen() const
{
#ifdef _WIN32
	system("cls");
#else
	system("clear");
#endif
}

// Reads one full line from the keyboard
string GameEngine::readLine() const
{
	string line;
	if (!getline(cin, line))
	{
		throw InvalidInputException("the input has ended");
	}
	return trimText(line);
}

// Reads a whole number, throws if the player types anything else
int GameEngine::readInteger() const
{
	string line = readLine();
	int value = 0;
	if (!stringToInt(line, value))
	{
		throw InvalidInputException("please type a number only");
	}
	return value;
}

// Keeps asking until the player types Y or N
bool GameEngine::readYesNo() const
{
	while (true)
	{
		string answer = readLine();
		if (answer == "Y" || answer == "y")
		{
			return true;
		}
		if (answer == "N" || answer == "n")
		{
			return false;
		}
		cout << "Please type Y or N: ";
	}
}

// A normal valid action uses one turn
void GameEngine::useTurn()
{
	detective.incrementTurn();
}

// A wrong step uses one turn and also costs credibility
void GameEngine::wrongTurn()
{
	detective.incrementTurn();
	detective.reduceCredibility(wrongTurnPenalty);
}

// ----------------------------------------------------------------
//  loading data from the text files
// ----------------------------------------------------------------

// Reads rules.txt. If the file is missing or damaged the default rules are used.
void GameEngine::loadRules()
{
	// start with the defaults
	int turns = DEFAULT_MAX_TURNS;
	int credibility = DEFAULT_CREDIBILITY;
	int turnPenalty = DEFAULT_TURN_PENALTY;
	int wordPenalty = DEFAULT_WORD_PENALTY;
	string win = "Accuse Correct Culprit";
	string lose = "Credibility Zero Or Turns Exhausted";

	rulesFromFile = false;
	ifstream file("rules.txt");
	bool good = file.good();
	int found = 0;

	string line;
	while (good && getline(file, line))
	{
		line = trimText(line);
		if (line.length() == 0)
		{
			continue;
		}
		size_t equalSign = line.find('=');
		if (equalSign == string::npos)
		{
			good = false;
			break;
		}
		string key = trimText(line.substr(0, equalSign));
		string value = trimText(line.substr(equalSign + 1));
		int number = 0;

		if (key == "Max_Turns")
		{
			if (!stringToInt(value, number) || number <= 0) { good = false; }
			else { turns = number; found++; }
		}
		else if (key == "Starting_Credibility")
		{
			if (!stringToInt(value, number) || number <= 0) { good = false; }
			else { credibility = number; found++; }
		}
		else if (key == "Every_Wrong_Turn")
		{
			if (!stringToInt(value, number)) { good = false; }
			else { turnPenalty = (number < 0) ? -number : number; found++; }
		}
		else if (key == "Every_Wrong_Word")
		{
			if (!stringToInt(value, number)) { good = false; }
			else { wordPenalty = (number < 0) ? -number : number; found++; }
		}
		else if (key == "Win_Condition")
		{
			win = underscoreToSpace(value);
			found++;
		}
		else if (key == "Lose_Condition")
		{
			lose = underscoreToSpace(value);
			found++;
		}
		else
		{
			good = false; // unknown line means the file is damaged
		}
	}

	if (good && found == 6)
	{
		maxTurns = turns;
		startCredibility = credibility;
		wrongTurnPenalty = turnPenalty;
		wrongWordPenalty = wordPenalty;
		winCondition = win;
		loseCondition = lose;
		rulesFromFile = true;
	}
	else
	{
		// fall back to the default rules
		maxTurns = DEFAULT_MAX_TURNS;
		startCredibility = DEFAULT_CREDIBILITY;
		wrongTurnPenalty = DEFAULT_TURN_PENALTY;
		wrongWordPenalty = DEFAULT_WORD_PENALTY;
		winCondition = "Accuse Correct Culprit";
		loseCondition = "Credibility Zero Or Turns Exhausted";
	}
}

// Reads clue.txt: seven lines, each with the culprit role and its two words
void GameEngine::readClueFile(string roles[], string wordsOne[], string wordsTwo[])
{
	ifstream file("clue.txt");
	if (!file)
	{
		throw FileException("clue.txt was not found");
	}

	string line;
	string parts[3];
	int loaded = 0;
	bool headerSkipped = false;

	while (getline(file, line))
	{
		line = trimText(line);
		if (line.length() == 0)
		{
			continue;
		}
		if (!headerSkipped)
		{
			headerSkipped = true;
			continue;
		}
		if (loaded >= SUSPECT_COUNT)
		{
			throw FileException("clue.txt has more than 7 lines");
		}
		if (splitLine(line, parts, 3) != 3)
		{
			throw FileException("clue.txt is corrupted (wrong number of columns)");
		}
		roles[loaded] = parts[0];
		wordsOne[loaded] = toUpperText(parts[1]);
		wordsTwo[loaded] = toUpperText(parts[2]);
		if ((int)wordsOne[loaded].length() != Scrabble::WORD1_SIZE ||
			(int)wordsTwo[loaded].length() != Scrabble::WORD2_SIZE)
		{
			throw FileException("clue.txt is corrupted (Word_1 must have 7 and Word_2 must have 8 letters)");
		}
		loaded++;
	}

	if (loaded != SUSPECT_COUNT)
	{
		throw FileException("clue.txt must contain exactly 7 lines");
	}
}

// Makes the right kind of character object from the role written in characters.txt
Character* GameEngine::createCharacter(const string& name, const string& role, const string& nation)
{
	if (role == "Victim") { return new Victim(name, role, nation); }
	if (role == "Cook") { return new Cook(name, role, nation); }
	if (role == "Guard") { return new Guard(name, role, nation); }
	if (role == "Servant") { return new Servant(name, role, nation); }
	if (role == "Child") { return new Child(name, role, nation); }
	if (role == "Partner 1") { return new Partner(name, role, nation, 1); }
	if (role == "Partner 2") { return new Partner(name, role, nation, 2); }
	if (role == "PA") { return new PA(name, role, nation); }
	throw FileException("characters.txt has an unknown role: " + role);
}

// Deletes all characters from the heap
void GameEngine::clearCharacters()
{
	for (int i = 0; i < people.getCapacity(); i++)
	{
		delete people[i]; // virtual destructor deletes the real child object
		people[i] = nullptr;
	}
	culprit = nullptr;
}

// Reads characters.txt, creates the eight characters and gives each one the
// letter from the column of the chosen culprit.
void GameEngine::loadCharacters(const string& fileName, int columnIndex)
{
	ifstream file(fileName.c_str());
	if (!file)
	{
		throw FileException(fileName + " was not found");
	}

	clearCharacters();

	string line;
	string parts[12];
	int loaded = 0;
	bool headerSkipped = false;

	while (getline(file, line))
	{
		line = trimText(line);
		if (line.length() == 0)
		{
			continue;
		}
		if (!headerSkipped)
		{
			headerSkipped = true;
			continue;
		}
		if (loaded >= PEOPLE_COUNT)
		{
			throw FileException(fileName + " has more than 8 characters");
		}
		if (splitLine(line, parts, 12) != 12)
		{
			throw FileException(fileName + " is corrupted (wrong number of columns)");
		}
		int position = 0;
		if (!stringToInt(parts[3], position) || parts[4 + columnIndex].length() != 1)
		{
			throw FileException(fileName + " is corrupted (bad position or letter)");
		}

		people[loaded] = createCharacter(parts[0], parts[1], parts[2]);
		people[loaded]->setClue(toUpperChar(parts[4 + columnIndex][0]), position);

		// the file always has 0 in the isCulprit column, it is set here at run time
		if (parts[1] == culpritRole)
		{
			people[loaded]->setIsCulprit(true);
			culprit = people[loaded];
		}
		loaded++;
	}

	if (loaded != PEOPLE_COUNT)
	{
		throw FileException(fileName + " must contain exactly 8 characters");
	}
	if (culprit == nullptr)
	{
		throw FileException("no character in characters.txt has the role " + culpritRole);
	}
}

// Builds Word 1 and Word 2 from the loaded letters and checks them against clue.txt.
// If they do not match, the data files do not belong together.
void GameEngine::verifyWords(const string& wordOne, const string& wordTwo)
{
	string builtOne(Scrabble::WORD1_SIZE, '?');
	string builtTwo(Scrabble::WORD2_SIZE, '?');

	for (int i = 0; i < cottage.getLocationCount(); i++)
	{
		Clue clue = cottage.peekClue(i);
		if (clue.cluePosition < 1 || clue.cluePosition > Scrabble::WORD1_SIZE)
		{
			throw FileException("locations.txt has a position outside 1-7");
		}
		builtOne[clue.cluePosition - 1] = clue.clueLetter;
	}
	for (int i = 0; i < PEOPLE_COUNT; i++)
	{
		Clue clue = people[i]->getClue();
		if (clue.cluePosition < 1 || clue.cluePosition > Scrabble::WORD2_SIZE)
		{
			throw FileException("characters.txt has a position outside 1-8");
		}
		builtTwo[clue.cluePosition - 1] = clue.clueLetter;
	}

	if (builtOne != wordOne || builtTwo != wordTwo)
	{
		throw FileException("the letters in locations.txt and characters.txt do not make the words of clue.txt");
	}
}

// Loads everything needed for one new game and picks the culprit at random
void GameEngine::loadGameData()
{
	string roles[SUSPECT_COUNT];
	string wordsOne[SUSPECT_COUNT];
	string wordsTwo[SUSPECT_COUNT];
	readClueFile(roles, wordsOne, wordsTwo);

	// pick one of the seven suspects as culprit
	int culpritIndex = rand() % SUSPECT_COUNT;
	culpritRole = roles[culpritIndex];

	cottage = Cottage(); // fresh cottage (uses the assignment operator)
	cottage.loadFromFile("locations.txt", culpritIndex);
	loadCharacters("characters.txt", culpritIndex);
	verifyWords(wordsOne[culpritIndex], wordsTwo[culpritIndex]);

	scrabble = Scrabble(); // fresh board
	scrabble.loadWords(wordsOne[culpritIndex], wordsTwo[culpritIndex]);

	locationRack.clearRack();
	personRack.clearRack();
	culpritRevealed = false;
	endReason = "";
}

// ----------------------------------------------------------------
//  start up, menus and screens
// ----------------------------------------------------------------

// Called once at the start: reads the rules, starts the random generator
// and shows the title with a short story.
void GameEngine::initialize()
{
	srand((unsigned int)time(0));
	loadRules();

	printBanner("THE LOCKER HEIST");
	cout << " A wealthy business owner threw a party at his cottage." << endl;
	cout << " Someone robbed the locker hidden behind the bookshelf" << endl;
	cout << " of the study room. You are the detective hired to find" << endl;
	cout << " the culprit before your credibility runs out." << endl;
}

// One small step of the game. Main calls this again and again inside a loop.
void GameEngine::step()
{
	checkEndConditions();

	if (state == Won || state == Lost)
	{
		finishGame();
	}
	else if (state == Menu)
	{
		showMainMenu();
		int choice = readInteger();
		handleMainMenu(choice);
	}
	else if (state == Playing)
	{
		showGameMenu();
		int choice = readInteger();
		handleGameMenu(choice);
	}
}

void GameEngine::showMainMenu() const
{
	printBanner("THE LOCKER HEIST - MAIN MENU");
	cout << "   [1] New Game" << endl;
	cout << "   [2] View Leader/Score Board" << endl;
	cout << "   [3] About" << endl;
	cout << "   [4] Rules" << endl;
	cout << "   [5] Exit" << endl;
	cout << "--------------------------------------------------" << endl;
	cout << "Choice: ";
}

// Runs the option chosen in the main menu
void GameEngine::handleMainMenu(int choice)
{
	if (choice < NewGame || choice > ExitMenu)
	{
		throw InvalidInputException("choose a number from 1 to 5");
	}

	MenuChoice selected = (MenuChoice)choice;
	switch (selected)
	{
	case NewGame:
		startNewGame();
		break;
	case ViewScoreBoard:
		if (scoreBoard == nullptr)
		{
			throw FileException("no score board is connected to the game");
		}
		scoreBoard->displayScores();
		break;
	case About:
		showAbout();
		break;
	case Rules:
		showRules();
		break;
	case ExitMenu:
		state = Exit;
		break;
	}
}

// Prints about.txt
void GameEngine::showAbout() const
{
	ifstream file("about.txt");
	if (!file)
	{
		throw FileException("about.txt was not found");
	}
	cout << endl;
	string line;
	while (getline(file, line))
	{
		cout << line << endl;
	}
}

// Prints the rules that are in use
void GameEngine::showRules() const
{
	printBanner("RULES");
	cout << " Maximum turns        : " << maxTurns << endl;
	cout << " Starting credibility : " << startCredibility << endl;
	cout << " Every wrong turn     : -" << wrongTurnPenalty << " credibility" << endl;
	cout << " Every wrong word     : -" << wrongWordPenalty << " credibility" << endl;
	cout << " Win condition        : " << winCondition << endl;
	cout << " Lose condition       : " << loseCondition << endl;
	cout << " Viewing the board does not use a turn." << endl;
	if (!rulesFromFile)
	{
		cout << " (rules.txt was missing or corrupted, so the default rules are shown)" << endl;
	}
}

// Creates a fresh game: asks the name, loads the data files and starts playing
void GameEngine::startNewGame()
{
	printBanner("THE LOCKER HEIST - NEW GAME");

	// the name is read with the overloaded >> operator of Character
	cout << "Enter detective name: ";
	cin >> detective;
	if (!cin)
	{
		throw InvalidInputException("the input has ended");
	}
	string name = detective.getCharacterName();
	while (name.length() == 0)
	{
		cout << "The name cannot be empty. Enter detective name: ";
		cin >> detective;
		if (!cin)
		{
			throw InvalidInputException("the input has ended");
		}
		name = detective.getCharacterName();
	}

	// the name must not contain spaces, so ask what to use instead
	if (name.find(' ') != string::npos)
	{
		cout << "A name cannot contain spaces. Use underscore (_) or dot (.) instead? ";
		string answer = readLine();
		while (answer != "_" && answer != ".")
		{
			cout << "Please type _ or . only: ";
			answer = readLine();
		}
		for (int i = 0; i < (int)name.length(); i++)
		{
			if (name[i] == ' ')
			{
				name[i] = answer[0];
			}
		}
	}
	// the bar sign is used as separator in the score file, so it is not allowed
	for (int i = 0; i < (int)name.length(); i++)
	{
		if (name[i] == '|')
		{
			name[i] = '_';
		}
	}

	// load all data first; if a file is damaged the game does not start
	loadGameData();
	detective.resetForNewGame(name, startCredibility);
	state = Playing;

	cout << endl;
	cout << " A culprit has been secretly chosen. The game begins!" << endl;
	cout << " Maximum turns: " << maxTurns << " | Starting credibility: " << startCredibility << endl;
	cout << " Wrong turn: -" << wrongTurnPenalty << " | Wrong word: -" << wrongWordPenalty << endl;
	cout << " Win: " << winCondition << " | Lose: " << loseCondition << endl;
}

// Shows the status lines and the game menu (shown on every turn)
void GameEngine::showGameMenu() const
{
	cout << endl;
	showStatus();
	cout << endl;
	cout << "-------- Game Menu --------" << endl;
	cout << "   [1] Visit a Location" << endl;
	cout << "   [2] Interview a Person" << endl;
	cout << "   [3] View Scrabble Board (free - no turn)" << endl;
	cout << "   [4] Form a Word" << endl;
	cout << "   [5] Accuse a Suspect" << endl;
	cout << "   [6] Quit" << endl;
	cout << "--- TURN " << (detective.getTurns() + 1) << " ---" << endl;
	cout << "Choice: ";
}

// Credibility, turns, racks and the board in one place
void GameEngine::showStatus() const
{
	cout << "Detective: " << detective.getCharacterName()
		<< " | Credibility: " << detective.getCredibility()
		<< " | Turns used: " << detective.getTurns() << " of " << maxTurns << endl;
	cout << "Rack (locations): ";
	locationRack.displayRack();
	cout << "Rack (people)   : ";
	personRack.displayRack();
	cout << scrabble;
}

// Runs the option chosen in the game menu
void GameEngine::handleGameMenu(int choice)
{
	switch (choice)
	{
	case 1:
		visitLocation();
		break;
	case 2:
		interviewPerson();
		break;
	case 3:
		viewBoard();
		break;
	case 4:
		formWord();
		break;
	case 5:
		accuseSuspect();
		break;
	case 6:
		quitGame();
		break;
	default:
		throw InvalidInputException("choose a number from 1 to 6");
	}
}

// ----------------------------------------------------------------
//  game actions
// ----------------------------------------------------------------

// Visit one of the seven locations and collect its letter
void GameEngine::visitLocation()
{
	printBanner("LOCATION MENU");
	cottage.displayLocations();
	cout << "Pick: ";
	int pick = readInteger();

	if (pick < 1 || pick > cottage.getLocationCount())
	{
		wrongTurn();
		throw InvalidInputException("there is no location with that number (-" +
			intToText(wrongTurnPenalty) + " credibility)");
	}
	int index = pick - 1;
	string placeName = cottage.getLocationName(index);

	if (cottage.isSearched(index))
	{
		cout << "You have already searched the " << placeName << ". Search it again? (Y/N): ";
		if (!readYesNo())
		{
			cout << "Going back to the game menu." << endl;
			return;
		}
		Clue again = cottage.peekClue(index);
		useTurn();
		cout << "Letter " << again.clueLetter << " is at position " << again.cluePosition
			<< " of Word 1 (it is already on the board)." << endl;
		return;
	}

	cout << "You have NOT searched the " << placeName << " yet. Search? (Y/N): ";
	if (!readYesNo())
	{
		cout << "Going back to the game menu." << endl;
		return;
	}

	// first search: put the letter on the board, then in the rack, then mark the place
	Clue clue = cottage.peekClue(index);
	scrabble.placeLetter(clue);
	locationRack.addTile(clue.clueLetter, clue.cluePosition);
	cottage.searchLocation(index);
	useTurn();
	cout << "Letter " << clue.clueLetter << " collected at position " << clue.cluePosition
		<< " of Word 1." << endl;
	cout << "Letter has been placed." << endl;
}

// Interview one of the eight people and collect his or her letter
void GameEngine::interviewPerson()
{
	printBanner("CHARACTER MENU");
	for (int i = 0; i < people.getCapacity(); i++)
	{
		Character* person = people[i];
		// GameEngine is a friend of Character, so it can read these private members
		cout << "[" << (i + 1) << "] " << person->characterName << " (" << person->characterRole << ") - "
			<< (person->interviewed ? "Interviewed" : "NOT Interviewed") << endl;
	}
	cout << "Pick: ";
	int pick = readInteger();

	if (pick < 1 || pick > people.getCapacity())
	{
		wrongTurn();
		throw InvalidInputException("there is no person with that number (-" +
			intToText(wrongTurnPenalty) + " credibility)");
	}
	Character* person = people[pick - 1];

	if (person->interviewed)
	{
		cout << "You have already interviewed " << person->characterName << ". Interview again? (Y/N): ";
		if (!readYesNo())
		{
			cout << "Going back to the game menu." << endl;
			return;
		}
		Clue again = person->getClue();
		useTurn();
		cout << "Letter " << again.clueLetter << " is at position " << again.cluePosition
			<< " of Word 2 (it is already on the board)." << endl;
		return;
	}

	cout << "You have NOT interviewed " << person->characterName << " yet. Interview? (Y/N): ";
	if (!readYesNo())
	{
		cout << "Going back to the game menu." << endl;
		return;
	}

	// some people only talk to a detective who has enough credibility
	int needed = person->getRequiredCredibility();
	if (detective.getCredibility() < needed)
	{
		wrongTurn();
		throw ConditionNotMetException(person->characterName + " refuses to talk. Credibility of " +
			intToText(needed) + " is needed (-" +
			intToText(wrongTurnPenalty) + " credibility)");
	}

	Clue clue = person->getClue();
	scrabble.placeLetter(clue);
	personRack.addTile(clue.clueLetter, clue.cluePosition);
	person->interviewed = true;
	useTurn();
	cout << "Interviewed: " << *person << endl;
	cout << "Letter " << clue.clueLetter << " collected at position " << clue.cluePosition
		<< " of Word 2." << endl;
	cout << "Placed." << endl;
}

// Shows the board and the racks. This does not use a turn.
void GameEngine::viewBoard() const
{
	printBanner("SCRABBLE BOARD");
	cout << "Rack (locations): ";
	locationRack.displayRack();
	cout << "Rack (people)   : ";
	personRack.displayRack();
	cout << scrabble;
}

// The detective types a word of a completed row
void GameEngine::formWord()
{
	cout << "Which word do you want to form?" << endl;
	cout << "[1] Word 1 (7 letters from locations)" << endl;
	cout << "[2] Word 2 (8 letters from people)" << endl;
	cout << "Pick: ";
	int pick = readInteger();

	if (pick != 1 && pick != 2)
	{
		wrongTurn();
		throw InvalidInputException("choose 1 or 2 (-" + intToText(wrongTurnPenalty) + " credibility)");
	}
	WordRow row = (pick == 1) ? Word1 : Word2;

	if (scrabble.isSolved(row))
	{
		cout << "You have already solved this word." << endl;
		return;
	}
	if (!scrabble.isRowComplete(row))
	{
		wrongTurn();
		throw WordIncompleteException("collect all letters of this row first (-" +
			intToText(wrongTurnPenalty) + " credibility)");
	}

	cout << "Type the word: ";
	cin >> scrabble; // the overloaded >> reads the word
	if (!cin)
	{
		throw InvalidInputException("the input has ended");
	}

	if (!scrabble.isTypedWordCorrect(row))
	{
		detective.reduceCredibility(wrongWordPenalty);
		useTurn();
		throw InvalidWordException("that word is wrong (-" + intToText(wrongWordPenalty) +
			" credibility). Try again.");
	}

	scrabble.markSolved(row);
	useTurn();
	cout << "Correct! The word is " << scrabble.getPlacedWord(row) << "." << endl;

	// when both words are solved, the joined clue shows who the culprit is
	if (scrabble.isSolved(Word1) && scrabble.isSolved(Word2))
	{
		culpritRevealed = true;
		cout << endl;
		cout << "Both words solved:" << endl;
		cout << " " << (locationRack + personRack) << " = " << culprit->nationality << endl;
		cout << " The culprit is the " << culprit->characterRole << "!" << endl;
		cout << " Now use [5] Accuse a Suspect to catch the culprit." << endl;
	}
}

// The detective points at one suspect
void GameEngine::accuseSuspect()
{
	printBanner("ACCUSE A SUSPECT");

	int suspectIndex[PEOPLE_COUNT]; // remembers which people are suspects
	int suspectTotal = 0;
	for (int i = 0; i < people.getCapacity(); i++)
	{
		if (people[i]->isSuspectPerson()) // polymorphic call, the victim says false
		{
			suspectIndex[suspectTotal] = i;
			suspectTotal++;
			cout << "[" << suspectTotal << "] " << people[i]->characterName
				<< " (" << people[i]->characterRole << ")" << endl;
		}
	}
	cout << "Pick: ";
	int pick = readInteger();

	if (pick < 1 || pick > suspectTotal)
	{
		wrongTurn();
		throw InvalidInputException("there is no suspect with that number (-" +
			intToText(wrongTurnPenalty) + " credibility)");
	}
	Character* accused = people[suspectIndex[pick - 1]];
	cout << "Accuse: " << accused->characterName << " (" << accused->characterRole << ")" << endl;

	if (accused->isCulprit)
	{
		useTurn();
		cout << accused->characterName << " is the culprit!" << endl;
		state = Won;
	}
	else
	{
		wrongTurn();
		throw WrongAccusationException(accused->characterName + " is innocent (-" +
			intToText(wrongTurnPenalty) + " credibility)");
	}
}

// The detective gives up, the game counts as a loss
void GameEngine::quitGame()
{
	cout << "Do you really want to quit this game? It will be counted as a loss. (Y/N): ";
	if (readYesNo())
	{
		endReason = "You quit the investigation.";
		state = Lost;
	}
}

// Looks if the game is over because of credibility or turns
void GameEngine::checkEndConditions()
{
	if (state != Playing)
	{
		return;
	}
	if (detective.getCredibility() <= 0)
	{
		endReason = "Your credibility reached zero.";
		state = Lost;
	}
	else if (detective.getTurns() >= maxTurns)
	{
		endReason = "You ran out of turns.";
		state = Lost;
	}
}

// Shows WIN or LOSE, saves the score and returns to the main menu
void GameEngine::finishGame()
{
	bool won = (state == Won);
	string result = won ? "WIN" : "LOSE";
	int turnsLeft = maxTurns - detective.getTurns();
	if (turnsLeft < 0)
	{
		turnsLeft = 0;
	}

	cout << endl;
	cout << "==================================================" << endl;
	cout << "   " << detective.getCharacterName() << " " << result << "!" << endl;
	if (!won && endReason.length() > 0)
	{
		cout << "   " << endReason << endl;
	}
	cout << "   Final credibility: " << detective.getCredibility()
		<< " || Turns used: " << detective.getTurns() << endl;
	cout << "   Culprit: " << culprit->characterRole << " " << culprit->characterName << endl;
	cout << "==================================================" << endl;

	state = Menu; // set before saving, so an error cannot repeat this screen

	if (scoreBoard != nullptr)
	{
		scoreBoard->addScore(detective.getCharacterName(), result, detective.getCredibility(),
			turnsLeft, culprit->characterRole, getTodayDate());
	}

	cout << "Press Enter to go back to the main menu...";
	readLine();
	clearScreen();
	cout << "Screen Cleared!" << endl;
}