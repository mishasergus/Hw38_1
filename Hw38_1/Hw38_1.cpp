#include <iostream>
#include "httplib.h"
#include "SQL/sqlite3.h"
#include <string>
#include <fstream>
#include <vector>

using namespace httplib;

int callback(void* info, int size, char** arg, char** col_name) {
	for (int i = 0; i < size; i++) {
		std::cout << "[" << col_name[i] << "]";
		if (arg[i] != nullptr) {
			std::cout << arg[i];
		}
		else {
			std::cout << "NULL";
		}
		std::cout << std::endl;
	}
	std::cout << std::endl;
	return 0;
}

class Car {
private:
	double power;
	std::string model;
	std::string mark;
	std::string VIN;
	std::string color;
public:
	explicit Car(double power, std::string model, std::string mark, std::string VIN, std::string color) {
		this->power = power;
		this->model = std::move(model);
		this->mark = std::move(mark);
		this->VIN = std::move(VIN);
		this->color = std::move(color);
	}
	std::string get_info() {
		return "Power: " + std::to_string(power) + "\nModel: " + model + "\nMark: " + mark + "\nVIN: " + VIN + "\nColor: " + color + "\n";
	}
	void write_to_db(sqlite3* db) {
		std::string sql = "INSERT INTO CARS (POWER, MODEL, MARK, VIN, COLOR) VALUES (" + std::to_string(power) + ", '" + model + "', '" + mark + "', '" + VIN + "', '" + color + "')";
		char* msg = nullptr;
		if (sqlite3_exec(db, sql.c_str(), callback, nullptr, &msg) == SQLITE_OK) {
			std::cout << "Ok\n";
		}
		else {
			std::cout << "Error: " << msg << std::endl;
		}
		sqlite3_close(db);
	}
};

double power = 0;
std::string model = "";
std::string mark = "";
std::string VIN = "";
std::string color = "";
std::vector<Car*> cars;

bool checkVIN(std::string vin) {
	if (vin.length() != 17) {
		return false;
	}
	for (char c : vin) {
		if (!std::isalnum(c) || std::tolower(c) == 'i' || std::tolower(c) == 'o' || std::tolower(c) == 'q') {
			return false;
		}
	}
	return true;
}

void select_all(sqlite3* db) {
	std::string sql = "SELECT * FROM CARS";
	char* msg = nullptr;
	if (sqlite3_exec(db, sql.c_str(), callback, nullptr, &msg) == SQLITE_OK) {
		std::cout << "Ok\n";
	}
	else {
		std::cout << "Error: " << msg << std::endl;
	}
	sqlite3_close(db);
}

int main()
{
	Server server;
	sqlite3* db;
	if (sqlite3_open("car.db", &db) == SQLITE_OK) {
		std::cout << "OK\n";
	}
	else
	{
		std::cout << "ERROR\n";
	}
	std::string reqest = "CREATE TABLE IF NOT EXISTS CARS("
		"ID INTEGER PRIMARY KEY AUTOINCREMENT,"
		"POWER FLOAT CHECK(POWER > 0) NOT NULL,"
		"MODEL TEXT NOT NULL,"
		"MARK TEXT NOT NULL,"
		"VIN TEXT UNIQUE NOT NULL,"
		"COLOR NVARCHAR(100) NOT NULL"
		")";
	char* msg = nullptr;
	if (sqlite3_exec(db, reqest.c_str(), callback, nullptr, &msg) == SQLITE_OK) {
		std::cout << "OK\n";
	}
	else
	{
		std::cout << "ERROR: " << msg << std::endl;
	}

	select_all(db);

	server.Get("/", [](const Request& req, Response& res) {
		std::ifstream file("public/index.html");
		if (file.is_open()) {
			std::stringstream st;
			st << file.rdbuf();
			res.set_content(st.str(), "text/html");
		}
		});

	server.Post("/process", [](const Request& req, Response& res) {
		if (!req.has_param("power") || !req.has_param("model") || !req.has_param("mark") || !req.has_param("VIN") || !req.has_param("color")) {
			res.set_content("No name provided", "text/plain");
		}
		else {
			power = std::stod(req.get_param_value("power"));
			model = req.get_param_value("model");
			mark = req.get_param_value("mark");
			VIN = req.get_param_value("VIN");
			color = req.get_param_value("color");
			if (checkVIN(VIN)) {
				sqlite3* db;
				if (sqlite3_open("car.db", &db) == SQLITE_OK) {
					std::cout << "OK\n";
				}
				else
				{
					std::cout << "ERROR\n";
				}
				Car* car = new Car(power, model, mark, VIN, color);
				car->write_to_db(db);
				cars.push_back(car);

				std::cout << "Received data:\n" << car->get_info();
				res.set_content("Received data:\n" + car->get_info(), "text/plain");
			}
			else {
				res.set_content("Invalid VIN", "text/plain");
			}
		}
		});


	std::cout << "Server started with 9090, local post";
	server.listen("0.0.0.0", 9090);
}