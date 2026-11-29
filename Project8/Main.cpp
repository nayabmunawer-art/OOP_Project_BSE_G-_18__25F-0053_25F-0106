// ============================================================
//  Main.cpp  -  THE LOCKER HEIST
//  Driver file. It creates the GameEngine and keeps calling its step()
//  function until the player chooses Exit. Every game exception is
//  caught here, shown to the player, and the game goes on.
// ============================================================

#include "Heist.h"

int main()
{
	// the score board lives outside of the engine, the engine only uses it (association)
	ScoreBoard board("scoreBoard.txt");

	// there is only one engine in the whole program (Singleton)
	GameEngine& engine = GameEngine::getInstance();
	engine.setScoreBoard(&board);

	// startup screen: reads rules.txt and shows the title
	try
	{
		engine.initialize();
	}
	catch (GameException& error)
	{
		cout << endl << error.getMessage() << endl;
	}

	// main loop of the program, one step of the game per round
	while (engine.getState() != Exit && !cin.eof())
	{
		try
		{
			engine.step();
		}
		catch (GameException& error)
		{
			// all invalid inputs, wrong moves and file problems arrive here
			cout << endl << error.getMessage() << endl;
		}
	}

	cout << endl << "Thank you for playing THE LOCKER HEIST. Goodbye!" << endl;
	GameEngine::destroyInstance();
	system("pause");
	return 0;
}