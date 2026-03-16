// Hotel Booking System
// Functional Requirements:
// 1. The system should allow users to search and book hotel rooms.
// 2. It should manage room inventory and availability.
// 3. It should support user registration and authentication.
// 4. It should handle booking cancellations and modifications.
// 5. It should process payments and refunds.
// 6. It should generate booking confirmations and invoices.
// 7. It should support different room types and rates.
// Non-Functional Requirements:
// 1. The system should be scalable for multiple hotels and users.
// 2. The system should be secure and protect payment data.
// 3. The system should be reliable and available.
// 4. The system should be easy to maintain and extend.


#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <optional>
#include <algorithm>

// Enums
enum class RoomType { Single, Double, Family };
enum class PaymentType { Booking, Refund };

// Forward declarations
class User;
class Booking;
class Invoice;

// Room base class
class Room {
protected:
	int roomNumber;
	RoomType type;
	bool isPoolView;
	bool isBooked;
public:
	Room(int num, RoomType t, bool poolView)
		: roomNumber(num), type(t), isPoolView(poolView), isBooked(false) {}
	virtual ~Room() = default;
	int getRoomNumber() const { return roomNumber; }
	RoomType getType() const { return type; }
	bool getPoolView() const { return isPoolView; }
	bool getBooked() const { return isBooked; }
	void setBooked(bool booked) { isBooked = booked; }
};

// Factory for Room creation
class RoomFactory {
public:
	static std::unique_ptr<Room> createRoom(int num, RoomType type, bool poolView) {
		return std::make_unique<Room>(num, type, poolView);
	}
};

// Floor class
class Floor {
	int floorNumber;
	std::vector<std::unique_ptr<Room>> rooms;
public:
	Floor(int num) : floorNumber(num) {}
	void addRoom(std::unique_ptr<Room> room) { rooms.push_back(std::move(room)); }
	int getFloorNumber() const { return floorNumber; }
	std::vector<Room*> getRoomsByType(RoomType type, bool poolView = false) {
		std::vector<Room*> result;
		for (auto& r : rooms) {
			if (r->getType() == type && (!poolView || r->getPoolView())) {
				result.push_back(r.get());
			}
		}
		return result;
	}
	std::vector<Room*> getAllRooms() {
		std::vector<Room*> result;
		for (auto& r : rooms) result.push_back(r.get());
		return result;
	}
};

// User class
class User {
	std::string username;
	std::string password;
public:
	User(const std::string& u, const std::string& p) : username(u), password(p) {}
	const std::string& getUsername() const { return username; }
	bool authenticate(const std::string& p) const { return password == p; }
};

// Strategy Pattern for Booking
class BookingStrategy {
public:
	virtual Room* selectRoom(const std::vector<Floor*>& floors, RoomType type) = 0;
	virtual ~BookingStrategy() = default;
};

// 1. Pool View Room Strategy
class PoolViewBookingStrategy : public BookingStrategy {
public:
	Room* selectRoom(const std::vector<Floor*>& floors, RoomType type) override {
		for (auto* floor : floors) {
			for (auto* room : floor->getRoomsByType(type, true)) {
				if (!room->getBooked()) return room;
			}
		}
		return nullptr;
	}
};

// 2. Higher Floor Booking Strategy
class HigherFloorBookingStrategy : public BookingStrategy {
public:
	Room* selectRoom(const std::vector<Floor*>& floors, RoomType type) override {
		for (auto it = floors.rbegin(); it != floors.rend(); ++it) {
			for (auto* room : (*it)->getRoomsByType(type)) {
				if (!room->getBooked()) return room;
			}
		}
		return nullptr;
	}
};

// 3. Lower Floor Booking Strategy
class LowerFloorBookingStrategy : public BookingStrategy {
public:
	Room* selectRoom(const std::vector<Floor*>& floors, RoomType type) override {
		for (auto* floor : floors) {
			for (auto* room : floor->getRoomsByType(type)) {
				if (!room->getBooked()) return room;
			}
		}
		return nullptr;
	}
};

// Strategy Pattern for Pricing
class PricingStrategy {
public:
	virtual double calculatePrice(const Room& room, int nights, int floor) = 0;
	virtual ~PricingStrategy() = default;
};

class DefaultPricingStrategy : public PricingStrategy {
	double baseRates[3] = {100, 150, 200}; // Single, Double, Family
	double poolViewPremium = 1.2;
	double highFloorPremium = 1.1;
public:
	double calculatePrice(const Room& room, int nights, int floor) override {
		double rate = baseRates[static_cast<int>(room.getType())];
		if (room.getPoolView()) rate *= poolViewPremium;
		if (floor > 2) rate *= highFloorPremium;
		return rate * nights;
	}
};

// Invoice class
class Invoice {
	int bookingId;
	double amount;
	std::string details;
public:
	Invoice(int id, double amt, const std::string& det) : bookingId(id), amount(amt), details(det) {}
	void print() const {
		std::cout << "Invoice for Booking ID: " << bookingId << "\nAmount: $" << amount << "\nDetails: " << details << std::endl;
	}
};

// Booking class
class Booking {
	int id;
	User* user;
	Room* room;
	int floor;
	int nights;
	double price;
	bool active;
public:
	Booking(int i, User* u, Room* r, int f, int n, double p)
		: id(i), user(u), room(r), floor(f), nights(n), price(p), active(true) {}
	int getId() const { return id; }
	bool isActive() const { return active; }
	void cancel() { active = false; if(room) room->setBooked(false); }
	double getPrice() const { return price; }
	Room* getRoom() const { return room; }
	User* getUser() const { return user; }
	int getFloor() const { return floor; }
	int getNights() const { return nights; }
};

// Payment class
class Payment {
public:
	static bool process(PaymentType type, double amount) {
		std::cout << (type == PaymentType::Booking ? "Processing payment: $" : "Processing refund: $") << amount << std::endl;
		return true;
	}
};

// Singleton Hotel class
class Hotel {
	std::string name;
	std::vector<std::unique_ptr<Floor>> floors;
	std::map<std::string, std::unique_ptr<User>> users;
	std::map<int, std::unique_ptr<Booking>> bookings;
	std::map<int, std::unique_ptr<Invoice>> invoices;
	std::unique_ptr<BookingStrategy> bookingStrategy;
	std::unique_ptr<PricingStrategy> pricingStrategy;
	int nextBookingId = 1;

	Hotel(const std::string& n) : name(n) {
		bookingStrategy = std::make_unique<HigherFloorBookingStrategy>();
		pricingStrategy = std::make_unique<DefaultPricingStrategy>();
	}
public:
	static Hotel& getInstance(const std::string& n = "MyHotel") {
		static Hotel instance(n);
		return instance;
	}
	Hotel(const Hotel&) = delete;
	void operator=(const Hotel&) = delete;

	void addFloor(int floorNum) {
		floors.push_back(std::make_unique<Floor>(floorNum));
	}
	void addRoomToFloor(int floorNum, int roomNum, RoomType type, bool poolView) {
		for (auto& f : floors) {
			if (f->getFloorNumber() == floorNum) {
				f->addRoom(RoomFactory::createRoom(roomNum, type, poolView));
				return;
			}
		}
	}
	bool registerUser(const std::string& username, const std::string& password) {
		if (users.count(username)) return false;
		users[username] = std::make_unique<User>(username, password);
		return true;
	}
	User* login(const std::string& username, const std::string& password) {
		if (users.count(username) && users[username]->authenticate(password))
			return users[username].get();
		return nullptr;
	}
	void setBookingStrategy(std::unique_ptr<BookingStrategy> strat) {
		bookingStrategy = std::move(strat);
	}
	void setPricingStrategy(std::unique_ptr<PricingStrategy> strat) {
		pricingStrategy = std::move(strat);
	}
	Booking* bookRoom(User* user, RoomType type, int nights) {
		std::vector<Floor*> floorPtrs;
		for (auto& f : floors) floorPtrs.push_back(f.get());
		Room* room = bookingStrategy->selectRoom(floorPtrs, type);
		if (!room) return nullptr;
		int floorNum = -1;
		for (auto& f : floors) {
			for (auto* r : f->getAllRooms()) {
				if (r == room) floorNum = f->getFloorNumber();
			}
		}
		double price = pricingStrategy->calculatePrice(*room, nights, floorNum);
		if (!Payment::process(PaymentType::Booking, price)) return nullptr;
		room->setBooked(true);
		auto booking = std::make_unique<Booking>(nextBookingId, user, room, floorNum, nights, price);
		auto invoice = std::make_unique<Invoice>(nextBookingId, price, "Room " + std::to_string(room->getRoomNumber()));
		invoices[nextBookingId] = std::move(invoice);
		bookings[nextBookingId] = std::move(booking);
		return bookings[nextBookingId++].get();
	}
	bool cancelBooking(int bookingId) {
		if (!bookings.count(bookingId) || !bookings[bookingId]->isActive()) return false;
		bookings[bookingId]->cancel();
		Payment::process(PaymentType::Refund, bookings[bookingId]->getPrice());
		return true;
	}
	void printInvoice(int bookingId) {
		if (invoices.count(bookingId)) invoices[bookingId]->print();
	}
	void setRoomRates(double single, double dbl, double family) {
		// For demonstration, not implemented in pricing strategy
	}
};

// Example usage (can be removed/commented for production)
int main() {
	auto& hotel = Hotel::getInstance("GrandHotel");
	hotel.addFloor(1); hotel.addFloor(2); hotel.addFloor(3);
	hotel.addRoomToFloor(1, 101, RoomType::Single, false);
	hotel.addRoomToFloor(1, 102, RoomType::Double, true);
	hotel.addRoomToFloor(2, 201, RoomType::Family, false);
	hotel.addRoomToFloor(3, 301, RoomType::Single, true);
	hotel.registerUser("alice", "pass1");
	hotel.registerUser("bob", "pass2");
	User* alice = hotel.login("alice", "pass1");
	if (alice) {
		Booking* b = hotel.bookRoom(alice, RoomType::Single, 2);
		if (b) {
			std::cout << "Booking successful!\n";
			hotel.printInvoice(b->getId());
		}
	}
	// Cancel booking
	hotel.cancelBooking(1);
	return 0;
}
