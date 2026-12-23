#include "minicraft/core/CrashHandler.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/io/ClipboardHandler.h"
#include "minicraft/util/Logging.h"
#include "platform/Platform.h"

namespace minicraft {

void CrashHandler::crashHandle(Throwable* throwable) {
	crashHandle(throwable, new CrashHandler::ErrorInfo(true));
}

void CrashHandler::crashHandle(Throwable* throwable, CrashHandler::ErrorInfo* info) {
	Logging::CRASHHANDLER->error(throwable);

	Logging::CRASHHANDLER->error(
		box(u"Crash: "_s + info->type->name_ + u": "_s + info->title + (info->message != nullptr ? u": "_s + info->message : u""_s)));

	String stackTrace = throwable->toString();
	Array<String> buttons = Array<String> {u"Copy Error"_s, u"Exit Program"_s};
	while (platform::MessageDialog::show(info->serious ? platform::MessageDialog::ERROR : platform::MessageDialog::WARNING,
			   u"Crash: "_s + info->type->name_, getDialogText(info, stackTrace), buttons, 1)
		   == 0) {
		copyError(info, stackTrace);
	}

	// Exits the program when the dialog closes.
	Logging::CRASHHANDLER->error(box(u"Application closes due to the crash."_s));
	System::exit(info->type->exitCode);
}

void CrashHandler::errorHandle(Throwable* throwable) {
	errorHandle(throwable, new CrashHandler::ErrorInfo());
}

void CrashHandler::errorHandle(Throwable* throwable, CrashHandler::ErrorInfo* info) {
	errorHandle(throwable, info, (Action*)nullptr);
}

void CrashHandler::errorHandle(Throwable* throwable, CrashHandler::ErrorInfo* info, Action* handling) {
	throwable->printStackTrace();

	Logging::CRASHHANDLER->error(
		box(info->type->name_ + u": "_s + info->title + (info->message != nullptr ? u": "_s + info->message : u""_s)));

	String stackTrace = throwable->toString();
	ArrayList<String>* buttons = new ArrayList<String>();
	buttons->add(u"Copy Error"_s); // Copies the information of the error.
	if (info->serious || info->type == CrashHandler::ErrorInfo::ErrorType::REPORT) {
		// Ability to exit program when the error is serious or error report.
		buttons->add(u"Exit Program"_s);
	}
	if (handling != nullptr) {
		buttons->add(u"Ignore"_s);
	} // Continues the program without handling the error with the callback.
	buttons->add(u"Continue"_s); // Continues the program and also handles the error with the callback.

	int icon = info->serious                                              ? platform::MessageDialog::ERROR
			   : info->type == CrashHandler::ErrorInfo::ErrorType::REPORT ? platform::MessageDialog::INFORMATION
																		  : platform::MessageDialog::WARNING;
	String choice = u"Copy Error"_s;
	while (choice.equals(u"Copy Error"_s)) {
		int index = platform::MessageDialog::show(icon, u"Error: "_s + info->type->name_, getDialogText(info, stackTrace),
			buttons->toArray(newArray<String>(0)), buttons->size() - 1);
		choice = index < 0 ? u"Continue"_s : buttons->get(index);
		if (choice.equals(u"Copy Error"_s)) {
			copyError(info, stackTrace);
		}
	}

	if (choice.equals(u"Exit Program"_s)) {
		Logging::CRASHHANDLER->error(box(u"Application closes due to the error."_s));
		System::exit(info->type->exitCode);
	} else if (choice.equals(u"Continue"_s) && handling != nullptr) {
		handling->act();
	}
}

String CrashHandler::getDialogText(CrashHandler::ErrorInfo* info, String stackTrace) {
	return info->title + u"\n"_s + (info->message != nullptr && info->message.length() > 0 ? info->message + u"\n"_s : u""_s) + u"\n"_s
		   + stackTrace;
}

void CrashHandler::copyError(CrashHandler::ErrorInfo* info, String stackTrace) {
	(new ClipboardHandler())
		->setClipboardContents(info->type->name_ + u": "_s + info->title + (info->message != nullptr ? u": "_s + info->message : u""_s)
							   + u"\n"_s + stackTrace);
}

CrashHandler::ErrorInfo::ErrorInfo() : ErrorInfo(false) {}

CrashHandler::ErrorInfo::ErrorInfo(bool crashing)
	: ErrorInfo(crashing ? u"General Application Crash"_s : u"General Application Error"_s,
		  crashing ? CrashHandler::ErrorInfo::ErrorType::DEFAULT : CrashHandler::ErrorInfo::ErrorType::REPORT) {}

CrashHandler::ErrorInfo::ErrorInfo(String topic) : ErrorInfo(topic, CrashHandler::ErrorInfo::ErrorType::DEFAULT) {}

CrashHandler::ErrorInfo::ErrorInfo(String topic, CrashHandler::ErrorInfo::ErrorType* type) : ErrorInfo(topic, type, type->exitCode != 0) {}

CrashHandler::ErrorInfo::ErrorInfo(String topic, CrashHandler::ErrorInfo::ErrorType* type, bool serious)
	: ErrorInfo(topic, type, serious, (String) nullptr) {}

CrashHandler::ErrorInfo::ErrorInfo(String topic, CrashHandler::ErrorInfo::ErrorType* type, String message)
	: ErrorInfo(topic, type, type->exitCode < 0, message) {}

CrashHandler::ErrorInfo::ErrorInfo(String topic, CrashHandler::ErrorInfo::ErrorType* type, bool serious, String message) {
	this->title = topic;
	this->type = type;
	this->message = message;
	this->serious = serious;
}

CrashHandler::ErrorInfo::ErrorType* CrashHandler::ErrorInfo::ErrorType::DEFAULT = nullptr;
CrashHandler::ErrorInfo::ErrorType* CrashHandler::ErrorInfo::ErrorType::UNEXPECTED = nullptr;
CrashHandler::ErrorInfo::ErrorType* CrashHandler::ErrorInfo::ErrorType::UNHANDLEABLE = nullptr;
CrashHandler::ErrorInfo::ErrorType* CrashHandler::ErrorInfo::ErrorType::SERIOUS = nullptr;
CrashHandler::ErrorInfo::ErrorType* CrashHandler::ErrorInfo::ErrorType::HANDLED = nullptr;
CrashHandler::ErrorInfo::ErrorType* CrashHandler::ErrorInfo::ErrorType::REPORT = nullptr;

Array<CrashHandler::ErrorInfo::ErrorType*> CrashHandler::ErrorInfo::ErrorType::values() {
	return {DEFAULT, UNEXPECTED, UNHANDLEABLE, SERIOUS, HANDLED, REPORT};
}

CrashHandler::ErrorInfo::ErrorType* CrashHandler::ErrorInfo::ErrorType::valueOf(String name) {
	return enumValueOf(values(), name);
}

void CrashHandler::ErrorInfo::ErrorType::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	DEFAULT = new CrashHandler::ErrorInfo::ErrorType(u"DEFAULT"_s, 0, -1, u"Unhandled error"_s);
	UNEXPECTED = new CrashHandler::ErrorInfo::ErrorType(u"UNEXPECTED"_s, 1, -2, u"Unexpected error"_s);
	UNHANDLEABLE = new CrashHandler::ErrorInfo::ErrorType(u"UNHANDLEABLE"_s, 2, -3, u"Unhandleable error"_s);
	SERIOUS = new CrashHandler::ErrorInfo::ErrorType(u"SERIOUS"_s, 3, 1, u"Serious error"_s);
	HANDLED = new CrashHandler::ErrorInfo::ErrorType(u"HANDLED"_s, 4, 0, u"Handled error"_s);
	REPORT = new CrashHandler::ErrorInfo::ErrorType(u"REPORT"_s, 5, 0, u"Error report"_s);
}

CrashHandler::ErrorInfo::ErrorType::ErrorType(String enumName, int enumOrdinal, int exitCode, String message)
	: Enum(enumName, enumOrdinal) {
	this->exitCode = exitCode;
	this->name_ = message;
}

} // namespace minicraft
