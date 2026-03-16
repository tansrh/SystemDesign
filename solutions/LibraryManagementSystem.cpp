// Library Management System
// Functional Requirements:
// 1. The system should allow users to search, borrow, and return books.
// 2. It should manage book inventory and track issued/available books.
// 3. It should support user registration and authentication.
// 4. It should handle overdue books and fines.
// 5. It should allow reservation of books.
// 6. It should support multiple book categories and authors.
// 7. It should generate reports (inventory, usage, etc.).
// Non-Functional Requirements:
// 1. The system should be secure and protect user data.
// 2. The system should be scalable for large libraries.
// 3. The system should be reliable and available.
// 4. The system should be easy to use and maintain.


#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <optional>
#include <algorithm>
#include <set>

// Enums
enum class BookCategory { Fiction, NonFiction, Science, History, Technology };
enum class UserRole { Member, Librarian };

// Forward declarations
class User;
class Book;
class Borrowing;
class Fine;
class Reservation;
class Report;

// Observer Pattern for notifications
class Observer {
public:
	virtual void notify(const std::string& message) = 0;
	virtual ~Observer() = default;
};

// Book class
class Book {
	int id;
	std::string title;
	std::string author;
	BookCategory category;
	bool isIssued;
	bool isReserved;
public:
	Book(int i, const std::string& t, const std::string& a, BookCategory c)
		: id(i), title(t), author(a), category(c), isIssued(false), isReserved(false) {}
	int getId() const { return id; }
	const std::string& getTitle() const { return title; }
	const std::string& getAuthor() const { return author; }
	BookCategory getCategory() const { return category; }
	bool getIssued() const { return isIssued; }
	bool getReserved() const { return isReserved; }
	void setIssued(bool issued) { isIssued = issued; }
	void setReserved(bool reserved) { isReserved = reserved; }
};

// Factory Pattern for Book creation
class BookFactory {
public:
	static std::unique_ptr<Book> createBook(int id, const std::string& title, const std::string& author, BookCategory category) {
		return std::make_unique<Book>(id, title, author, category);
	}
};

// User class
class User : public Observer {
	std::string username;
	std::string password;
	UserRole role;
public:
	User(const std::string& u, const std::string& p, UserRole r) : username(u), password(p), role(r) {}
	const std::string& getUsername() const { return username; }
	bool authenticate(const std::string& p) const { return password == p; }
	UserRole getRole() const { return role; }
	void notify(const std::string& message) override {
		std::cout << "Notification for " << username << ": " << message << std::endl;
	}
};

// Factory Pattern for User creation
class UserFactory {
public:
	static std::unique_ptr<User> createUser(const std::string& username, const std::string& password, UserRole role) {
		return std::make_unique<User>(username, password, role);
	}
};

// Strategy Pattern for Fine Calculation
class FineStrategy {
public:
	virtual double calculateFine(int overdueDays) = 0;
	virtual ~FineStrategy() = default;
};

class DefaultFineStrategy : public FineStrategy {
public:
	double calculateFine(int overdueDays) override {
		return overdueDays * 2.0; // $2 per day
	}
};

// Borrowing class
class Borrowing {
	int id;
	User* user;
	Book* book;
	int daysBorrowed;
	bool returned;
public:
	Borrowing(int i, User* u, Book* b, int days) : id(i), user(u), book(b), daysBorrowed(days), returned(false) {}
	int getId() const { return id; }
	User* getUser() const { return user; }
	Book* getBook() const { return book; }
	int getDaysBorrowed() const { return daysBorrowed; }
	bool isReturned() const { return returned; }
	void setReturned(bool r) { returned = r; }
};

// Reservation class
class Reservation {
	int id;
	User* user;
	Book* book;
	bool active;
public:
	Reservation(int i, User* u, Book* b) : id(i), user(u), book(b), active(true) {}
	int getId() const { return id; }
	User* getUser() const { return user; }
	Book* getBook() const { return book; }
	bool isActive() const { return active; }
	void cancel() { active = false; }
};

// Fine class
class Fine {
	int borrowingId;
	double amount;
public:
	Fine(int id, double amt) : borrowingId(id), amount(amt) {}
	void print() const {
		std::cout << "Fine for Borrowing ID: " << borrowingId << "\nAmount: $" << amount << std::endl;
	}
};

// Builder Pattern for Report
class Report {
	std::string content;
public:
	Report(const std::string& c) : content(c) {}
	void print() const { std::cout << content << std::endl; }
};

class ReportBuilder {
	std::string content;
public:
	ReportBuilder& addInventory(const std::vector<std::unique_ptr<Book>>& books) {
		content += "Inventory Report:\n";
		for (const auto& b : books) {
			content += "Book: " + b->getTitle() + ", Author: " + b->getAuthor() + "\n";
		}
		return *this;
	}
	ReportBuilder& addUsage(const std::vector<std::unique_ptr<Borrowing>>& borrowings) {
		content += "Usage Report:\n";
		for (const auto& br : borrowings) {
			content += "Borrowing ID: " + std::to_string(br->getId()) + ", User: " + br->getUser()->getUsername() + "\n";
		}
		return *this;
	}
	Report build() { return Report(content); }
};

// Singleton Library class
class Library {
	std::string name;
	std::vector<std::unique_ptr<Book>> books;
	std::vector<std::unique_ptr<Borrowing>> borrowings;
	std::vector<std::unique_ptr<Reservation>> reservations;
	std::map<std::string, std::unique_ptr<User>> users;
	std::vector<Observer*> observers;
	std::unique_ptr<FineStrategy> fineStrategy;
	int nextBookId = 1;
	int nextBorrowingId = 1;
	int nextReservationId = 1;

	Library(const std::string& n) : name(n) {
		fineStrategy = std::make_unique<DefaultFineStrategy>();
	}
public:
	static Library& getInstance(const std::string& n = "MyLibrary") {
		static Library instance(n);
		return instance;
	}
	Library(const Library&) = delete;
	void operator=(const Library&) = delete;

	void addBook(const std::string& title, const std::string& author, BookCategory category) {
		books.push_back(BookFactory::createBook(nextBookId++, title, author, category));
	}
	void addUser(const std::string& username, const std::string& password, UserRole role) {
		users[username] = UserFactory::createUser(username, password, role);
		observers.push_back(users[username].get());
	}
	User* login(const std::string& username, const std::string& password) {
		if (users.count(username) && users[username]->authenticate(password))
			return users[username].get();
		return nullptr;
	}
	Book* searchBook(const std::string& title) {
		for (auto& b : books) {
			if (b->getTitle() == title) return b.get();
		}
		return nullptr;
	}
	Borrowing* borrowBook(User* user, const std::string& title, int days) {
		Book* book = searchBook(title);
		if (!book || book->getIssued() || book->getReserved()) return nullptr;
		book->setIssued(true);
		auto borrowing = std::make_unique<Borrowing>(nextBorrowingId, user, book, days);
		borrowings.push_back(std::move(borrowing));
		return borrowings.back().get();
	}
	bool returnBook(int borrowingId, int overdueDays) {
		for (auto& br : borrowings) {
			if (br->getId() == borrowingId && !br->isReturned()) {
				br->setReturned(true);
				br->getBook()->setIssued(false);
				if (overdueDays > 0) {
					double fineAmt = fineStrategy->calculateFine(overdueDays);
					Fine fine(borrowingId, fineAmt);
					fine.print();
					notifyAll("Fine imposed for overdue book.");
				}
				return true;
			}
		}
		return false;
	}
	Reservation* reserveBook(User* user, const std::string& title) {
		Book* book = searchBook(title);
		if (!book || book->getIssued() || book->getReserved()) return nullptr;
		book->setReserved(true);
		auto reservation = std::make_unique<Reservation>(nextReservationId, user, book);
		reservations.push_back(std::move(reservation));
		notifyAll("Book reserved: " + title);
		return reservations.back().get();
	}
	void notifyAll(const std::string& message) {
		for (auto* obs : observers) obs->notify(message);
	}
	Report generateReport() {
		ReportBuilder builder;
		builder.addInventory(books).addUsage(borrowings);
		return builder.build();
	}
};

// Example usage (can be removed/commented for production)
int main() {
	auto& library = Library::getInstance("CentralLibrary");
	library.addBook("C++ Primer", "Lippman", BookCategory::Technology);
	library.addBook("1984", "Orwell", BookCategory::Fiction);
	library.addUser("alice", "pass1", UserRole::Member);
	library.addUser("bob", "pass2", UserRole::Librarian);
	User* alice = library.login("alice", "pass1");
	if (alice) {
		Borrowing* br = library.borrowBook(alice, "1984", 7);
		if (br) {
			std::cout << "Book borrowed successfully!\n";
			library.returnBook(br->getId(), 2); // 2 days overdue
		}
		Reservation* res = library.reserveBook(alice, "C++ Primer");
		if (res) std::cout << "Book reserved successfully!\n";
	}
	Report report = library.generateReport();
	report.print();
	return 0;
}
