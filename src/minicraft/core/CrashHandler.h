#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Action;

class CrashHandler : public Object {
public:
	class ErrorInfo;

	static void crashHandle(Throwable* throwable);

	/**
	 * This handles application crashing errors by giving notification to the user clearly.<br>
	 * The user can only exit the program.
	 */
	static void crashHandle(Throwable* throwable, CrashHandler::ErrorInfo* info);
	static void errorHandle(Throwable* throwable);
	static void errorHandle(Throwable* throwable, CrashHandler::ErrorInfo* info);

	/**
	 * This handles application crashing errors by giving notification to the user clearly.<br>
	 * The user can ignore the error, continue handling the error or exit the program (only in serious errors or error reports).
	 * @param handling The handling function of the error.
	 */
	static void errorHandle(Throwable* throwable, CrashHandler::ErrorInfo* info, Action* handling);

private:
	static String getDialogText(CrashHandler::ErrorInfo* info, String stackTrace);

	/**
	 * Copies the information of the error to the clipboard.
	 */
	static void copyError(CrashHandler::ErrorInfo* info, String stackTrace);

public:
	class ErrorInfo : public Object {
	public:
		class ErrorType;

		String title;
		CrashHandler::ErrorInfo::ErrorType* type = nullptr;
		String message;
		bool serious = false;
		ErrorInfo();
		explicit ErrorInfo(bool crashing);
		explicit ErrorInfo(String topic);
		ErrorInfo(String topic, CrashHandler::ErrorInfo::ErrorType* type);
		ErrorInfo(String topic, CrashHandler::ErrorInfo::ErrorType* type, bool serious);
		ErrorInfo(String topic, CrashHandler::ErrorInfo::ErrorType* type, String message);
		ErrorInfo(String topic, CrashHandler::ErrorInfo::ErrorType* type, bool serious, String message);

		/**
		 * The error types. Add more types when needed.
		 */
		class ErrorType : public Enum {
		public:
			/** The ordinals of the constants, to be used in switch statements. */
			enum Ordinal {
				ORD_DEFAULT,
				ORD_UNEXPECTED,
				ORD_UNHANDLEABLE,
				ORD_SERIOUS,
				ORD_HANDLED,
				ORD_REPORT,
			};

			static ErrorType* DEFAULT;
			static ErrorType* UNEXPECTED;
			static ErrorType* UNHANDLEABLE;
			static ErrorType* SERIOUS;
			static ErrorType* HANDLED;
			static ErrorType* REPORT;

			static Array<ErrorType*> values();
			static ErrorType* valueOf(String name);

			/**
			 * The exit codes are referring to https://www.techiedelight.com/exit-codes-java-system-exit-method/
			 */
			int exitCode = 0;
			String name_;
			ErrorType(String enumName, int enumOrdinal, int exitCode, String message);

			/** Runs the static initializers of this class once. */
			static void initClass();
		};
	};
};

} // namespace minicraft
