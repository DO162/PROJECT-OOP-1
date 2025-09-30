#include <iostream> // cout, endl
#include <fstream> // ofstream 
#include <string> // string
#include <windows.h> // HANDLE, COORD, SetConsoleCursorPosition, SetConsoleTextAttribute
#include <conio.h> // _kbhit, _getch
#pragma comment(lib, "winmm.lib") // PlaySoundA 
using namespace std;

// ---------------------- ENUMS ----------------------
enum Color : short { // цвета для SetConsoleTextAttribute
    BLACK, DARKBLUE, DARKGREEN, TURQUOISE, DARKRED,
    PURPLE, DARKYELLOW, GREY, DARKGREY, BLUE, GREEN,
    CYAN, RED, PINK, YELLOW, WHITE
};

enum Key : short { // коды клавиш
    LEFT = 75, RIGHT = 77, UP = 72, DOWN = 80,
    ENTER = 13, SPACE = 32, ESCAPE = 27, BACKSPACE = 8
};

// ---------------------- БАЗОВЫЙ КЛАСС ----------------------
class GameObject { // абстрактный класс для всех объектов игры
protected: // координаты объекта
    int x;
    int y;
public:
	GameObject(int x = 0, int y = 0) { // конструктор с параметрами по умолчанию
        this->x = x;
        this->y = y;
    }
	virtual void draw(HANDLE h) = 0; // чисто виртуальная функция отрисовки
	virtual ~GameObject() {} // виртуальный деструктор
	int getX() const { return x; } // геттеры и сеттеры для координат
	int getY() const { return y; } // геттеры и сеттеры для координат
	void setPosition(int nx, int ny) { x = nx; y = ny; } // сеттеры для координат
};

// ---------------------- КЛАСС ПОЛЯ ----------------------
class GameField { // игровое поле
private: // размеры поля
    int width;
    int height;
public:
	GameField(int width = 70, int height = 25) { // конструктор с параметрами по умолчанию
        this->width = width;
        this->height = height;
    }
	int getWidth() const { return width; } // геттеры для размеров
    int getHeight() const { return height; }

	void drawFrame(HANDLE h) { // отрисовка рамки
        SetConsoleTextAttribute(h, Color::RED);
		for (int Y = 0; Y < height; Y++) { // цикл по строкам
			for (int X = 0; X < width; X++) { // цикл по столбцам
				char s = ' '; // символ заполнения
				if (X == 0 || X == width - 1 || Y == 0 || Y == height - 1) // если на границе
					s = '#'; // символ границы
				cout << s; // вывод символа
            } 
            cout << '\n';
        }
    }
};

// ---------------------- КЛАСС ЯБЛОКА ----------------------
class Apple : public GameObject { // яблоко
public: // конструктор с параметрами по умолчанию
	Apple(int x = 0, int y = 0) { // конструктор с параметрами по умолчанию
        this->x = x;
        this->y = y;
    }
	void relocate(const GameField& field, int** snakeBody, int length) { // перемещение яблока
        int nx, ny; 
        bool collision;
		do { // ищем позицию, не пересекающуюся с телом змейки
			nx = rand() % (field.getWidth() - 2) + 1; // случайные координаты внутри поля
			ny = rand() % (field.getHeight() - 2) + 1; // случайные координаты внутри поля
			collision = false; // флаг пересечения
			for (int i = 0; i < length; ++i) { // проверяем все сегменты змейки
				if (snakeBody[i][0] == nx && snakeBody[i][1] == ny) { // проверка на пересечение с телом змейки
					collision = true; break; // если пересечение, ставим флаг и выходим из цикла
                }
            }
		} while (collision); // повторяем, пока не найдём подходящую позицию    
        x = nx;
        y = ny;
    }
	void draw(HANDLE h) { // отрисовка яблока
		COORD c{ x, y }; // координаты яблока
        SetConsoleCursorPosition(h, c); 
        SetConsoleTextAttribute(h, Color::RED);
        cout << 'o';
    }
};

// ---------------------- КЛАСС ЗМЕЙКИ ----------------------
class Snake : public GameObject { // змейка
private: // тело змейки
    int** body;       // динамический массив [x,y] сегментов
	char headChar; // символ головы
	char bodyChar; // символ тела
	int length; // текущая длина змейки
	int maxLength; // максимальная длина змейки
public:
	Snake(int startX, int startY, int maxLength = 0) { // конструктор с параметрами по умолчанию
        headChar = '0';
        bodyChar = '*';
        this->maxLength = maxLength;
        length = 1;

        body = new int* [maxLength];
        for (int i = 0; i < maxLength; ++i) {
            body[i] = new int[2];
        }
		body[0][0] = startX; // начальная позиция головы
		body[0][1] = startY; // начальная позиция головы
        x = startX;
        y = startY;
    }

	~Snake() { // деструктор
		for (int i = 0; i < maxLength; ++i) // освобождение памяти
			delete[] body[i]; // удаление каждого подмассива
		delete[] body; // удаление основного массива
    } 

	int getLength() const { return length; } // геттер текущей длины змейки
    int** getBody() const { return body; }

	void growTo(int nx, int ny) { // увеличение длины змейки
		if (length < maxLength) { // проверка на максимальную длину
			body[length][0] = nx; // добавление нового сегмента в конец
			body[length][1] = ny; // добавление нового сегмента в конец
			++length; // увеличение длины
			x = nx; // обновление координат головы
			y = ny; // обновление координат головы
        }
    }

	void moveTo(int nx, int ny) { // перемещение змейки
		for (int i = 0; i < length - 1; ++i) { // сдвиг всех сегментов вперёд
			body[i][0] = body[i + 1][0]; // сдвиг всех сегментов вперёд
			body[i][1] = body[i + 1][1]; // сдвиг всех сегментов вперёд
        }
		body[length - 1][0] = nx; // обновление головы
        body[length - 1][1] = ny;
		x = nx; // обновление координат головы
        y = ny;
    }

	void draw(HANDLE h) override { // отрисовка змейки
		for (int i = 0; i < length - 1; ++i) { // рисуем все сегменты, кроме головы
			COORD c{ body[i][0], body[i][1] }; // координаты сегмента
            SetConsoleCursorPosition(h, c);
            SetConsoleTextAttribute(h, Color::GREEN);
            cout << bodyChar;
        }
		COORD c{ body[length - 1][0], body[length - 1][1] }; // координаты головы
        SetConsoleCursorPosition(h, c);
        SetConsoleTextAttribute(h, Color::GREEN);
		cout << headChar; // рисуем голову
    }

	bool collidesWithSelf(int nx, int ny) const { // проверка на столкновение с собой
		for (int i = 0; i < length - 1; ++i) { // проверяем все сегменты, кроме головы
			if (body[i][0] == nx && body[i][1] == ny) // если координаты совпадают
				return true; // столкновение произошло
        } 
		return false; // столкновения нет
    }
};

// ---------------------- MUSIC MANAGER ----------------------
class MusicManager { // менеджер музыки
private: // пути к файлам
	string bgPath; // путь к фону
	string overPath; // путь к окончанию игры
public:
	MusicManager(const string& bgPath = "bg.wav", const string& overPath = "gameover.wav") { // конструктор с параметрами по умолчанию
		this->bgPath = bgPath; // путь к фону
		this->overPath = overPath; // путь к окончанию игры
    }   
	void start() { PlaySoundA(bgPath.c_str(), NULL, SND_ASYNC | SND_LOOP); } // запуск фоновой музыки
	void stop() { PlaySound(NULL, 0, 0); } // остановка музыки
	void playGameOver() { PlaySoundA(overPath.c_str(), NULL, SND_ASYNC); } // проигрывание музыки окончания игры
};

// ---------------------- ФАЙЛОВЫЙ МЕНЕДЖЕР ----------------------
template<typename T> // шаблонный класс для работы с файлами
class FileManager { // менеджер файлов
private:
	string filename; // имя файла
public:
	FileManager(const string& filename) { // конструктор с параметром имени файла
        this->filename = filename;
    }
	void save(const T& data) { // сохранение данных в файл
		ofstream fout(filename, ios::app); // открытие файла в режиме добавления
		if (!fout.is_open()) return; // проверка на успешное открытие
        fout.imbue(locale(".1251")); // короткий способ для Windows-1251
		fout << data << '\n'; // запись данных
		fout.close(); // закрытие файла
    }
};

// ---------------------- ОСНОВНОЙ КЛАСС ИГРЫ ----------------------
class Game { // основной класс игры
private:
	GameField field; // игровое поле
	Snake snake; // змейка
	Apple apple; // яблоко
	MusicManager music; // менеджер музыки
	FileManager<int> scoresFile; // файловый менеджер для рекордов
	FileManager<string> stringFile; // файловый менеджер для строк
	HANDLE h; // дескриптор консоли
	int dx, dy; // направление движения змейки
	int sleepTime; // время сна между кадрами
	static const int MAX_LENGTH = 10; // максимальная длина змейки
public:
    Game(int w = 70, int hgt = 25) : field(w, hgt), snake(w / 2, hgt / 2, 200), apple(0, 0),
		music("C:\\Users\\sdk26\\Downloads\\city-bgm-336601.WAV", "C:\\Users\\sdk26\\Downloads\\igra-ne-proidena.WAV"), scoresFile("records.txt"), stringFile("records.txt") { // конструктор с параметрами по умолчанию

        /*this->field = GameField(w, hgt); // игровое поле
        snake = Snake(w / 2, hgt / 2, 200); // змейка в центре поля, макс. длина 200
        apple = Apple(0, 0); // яблоко пока на (0,0)
        music = MusicManager("C:\\Users\\sdk26\\Downloads\\city-bgm-336601.WAV",
            "C:\\Users\\sdk26\\Downloads\\igra-ne-proidena.WAV"); // музыка
        scoresFile = FileManager<int>("records.txt"); // файл для сохранения рекордов*/


		h = GetStdHandle(STD_OUTPUT_HANDLE); // получение дескриптора консоли
		dx = 1; dy = 0; // начальное движение вправо
		sleepTime = 120; // скорость игры
        //MAX_LENGTH = 200; 
		CONSOLE_CURSOR_INFO cci{ sizeof(cci), FALSE }; // скрытие курсора
		cci.bVisible = FALSE; // скрытие курсора
		SetConsoleCursorInfo(h, &cci); // скрытие курсора
        SetConsoleOutputCP(866);
		srand(time(0)); // инициализация генератора случайных чисел
		apple.relocate(field, snake.getBody(), snake.getLength()); // начальное расположение яблока
    }

	void drawInfo() { // отрисовка информации сбоку
		COORD info{ field.getWidth() + 3, 0 }; // позиция для информации
        SetConsoleOutputCP(1251);
        SetConsoleCursorPosition(h, info);
        SetConsoleTextAttribute(h, Color::RED);
        cout << "Максимальная длина змейки: ";
        SetConsoleTextAttribute(h, Color::WHITE);
        cout << MAX_LENGTH;

		info.Y = 2; // позиция для информации
        SetConsoleCursorPosition(h, info);
        SetConsoleOutputCP(1251);
        SetConsoleTextAttribute(h, Color::RED);
        cout << "Поточная длина змейки: ";
        SetConsoleTextAttribute(h, Color::WHITE);
		cout << snake.getLength(); // текущая длина змейки

		info.Y = 4; // позиция для информации
        SetConsoleCursorPosition(h, info);
        SetConsoleTextAttribute(h, Color::RED);
        cout << "Количество собранных яблок: ";
        SetConsoleTextAttribute(h, Color::WHITE);
		cout << snake.getLength() - 1; // количество собранных яблок
        SetConsoleOutputCP(866);
    }

	void updateInfo() { // обновление информации сбоку
		COORD info{ field.getWidth() + 3, 2 }; // позиция для информации
        SetConsoleCursorPosition(h, info);
        SetConsoleOutputCP(1251);
        SetConsoleTextAttribute(h, Color::RED);
        cout << "Поточная длина змейки: ";
        SetConsoleTextAttribute(h, Color::WHITE);
		cout << snake.getLength(); // текущая длина змейки

		info.Y = 4; // позиция для информации
        SetConsoleCursorPosition(h, info);
        SetConsoleTextAttribute(h, Color::RED);
        cout << "Количество собранных яблок: ";
        SetConsoleTextAttribute(h, Color::WHITE);
		cout << snake.getLength() - 1; // количество собранных яблок
        SetConsoleOutputCP(866);
        SetConsoleTextAttribute(h, Color::GREEN);
    }

	void run() { // основной цикл игры
		system("cls"); // очистка экрана
		field.drawFrame(h); // отрисовка рамки
		drawInfo(); // отрисовка информации сбоку
		apple.draw(h); // отрисовка яблока
		snake.draw(h); // отрисовка змейки
		music.start(); // запуск музыки

		bool running = true; // флаг работы игры
		while (running) { // основной цикл игры
			Sleep(sleepTime); // задержка между кадрами
			if (_kbhit()) { // если нажата клавиша
				int k = _getch(); if (k == 0 || k == 224) k = _getch(); // обработка спец. клавиш
				switch (k) { // смена направления движения
				case Key::DOWN: dy = 1; dx = 0; break; // вниз
				case Key::UP: dy = -1; dx = 0; break; // вверх
				case Key::LEFT: dx = -1; dy = 0; break; // влево
				case Key::RIGHT: dx = 1; dy = 0; break; // вправо
				case Key::ESCAPE: running = false; break; // выход из игры
                }
            }
			int nx = snake.getX() + dx; // новые координаты головы
			int ny = snake.getY() + dy; // новые координаты головы
			if (nx == 0 || nx == field.getWidth() - 1 || ny == 0 || ny == field.getHeight() - 1) { running = false; break; } // столкновение со стеной
			if (nx == apple.getX() && ny == apple.getY()) { // съедание яблока
				snake.growTo(nx, ny); // увеличение змейки
                updateInfo(); //    
				if (snake.getLength() >= MAX_LENGTH) { running = false; break; } // проверка на максимальную длину
				apple.relocate(field, snake.getBody(), snake.getLength()); // перемещение яблока
				apple.draw(h); // отрисовка яблока
            }
			else { // обычное движение
				if (snake.collidesWithSelf(nx, ny)) { running = false; break; } // столкновение с собой
				COORD cTail{ snake.getBody()[0][0], snake.getBody()[0][1] }; // координаты хвоста для очистки
				SetConsoleCursorPosition(h, cTail); // очистка хвоста
				cout << ' '; // очистка хвоста
				snake.moveTo(nx, ny); // перемещение змейки
				snake.draw(h); // отрисовка змейки
            }
        }
		gameOver(); // окончание игры
    }

	void gameOver() { // окончание игры
		music.stop(); // остановка музыки
		music.playGameOver(); // проигрывание музыки окончания игры
		int score = snake.getLength() - 1; // количество собранных яблок
        //scoresFile.save(score);
		stringFile.save("Apples harvested: " + to_string(score)); // запись в файл
		stringFile.save("Length of the snake: " + to_string(snake.getLength())); // запись в файл
		stringFile.save("------------------------------"); // запись в файл


        SetConsoleOutputCP(1251);
		system("cls"); // очистка экрана
        //COORD pos{ (SHORT)10, (SHORT)5 };
        COORD END; // создание объекта для хранения координат завершения игры
		END.X = 52; // установка координаты X
		END.Y = 15; // установка координаты Y
        SetConsoleCursorPosition(h, END);
        SetConsoleTextAttribute(h, Color::RED);
        cout << "ИГРА ОКОНЧЕНА!" << endl;
        SetConsoleTextAttribute(h, Color::RED);
		END.X = 42; // установка координаты X
        END.Y = 17;
        SetConsoleCursorPosition(h, END);
        cout << "Ваш счет: " << score << endl;
        END.Y = 18;
        SetConsoleCursorPosition(h, END);
        cout << "Результат записан в файл records.txt" << endl;
        END.Y = 19;
        SetConsoleCursorPosition(h, END);
        cout << "Нажмите любую клавишу...";
		_getch(); // ожидание нажатия клавиши
        SetConsoleOutputCP(866);
    }
};

int main() { // точка входа
	Game game; // создание объекта игры
	game.run(); // запуск игры
	return 0; // выход из программы
}
