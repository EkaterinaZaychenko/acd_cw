// Menu.h - интерактивное меню и CLI-интерфейс для испытаний алгоритма.
#ifndef KRUSKAL_MENU_H
#define KRUSKAL_MENU_H

#include "Graph.h"
#include "MSTResult.h"
#include "Generator.h"
#include "Timer.h"

#include <string>
#include <vector>

namespace kruskal {

	// Интерактивный режим с меню.
	void runInteractive();

	// CLI-режим:
	//   --file <path>          загрузить граф из файла и найти MST
	//   --gen n m [seed]       сгенерировать связный граф (n вершин, m рёбер)
	//   --batch <dir>          пакетный прогон всех .txt в каталоге
	//   --benchmark            таблица времени (Release)
	//   --limits               оценка предельных объёмов данных
	//   --verbose              вывод пошагового протокола
	int runCli(int argc, char** argv);

} // namespace kruskal

#endif // KRUSKAL_MENU_H