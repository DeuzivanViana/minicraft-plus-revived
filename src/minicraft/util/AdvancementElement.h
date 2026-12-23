#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Inventory;
class Item;
class Recipe;
class Tile;

/**
 * World-wide.
 */
class AdvancementElement : public Object {
public:
	class ElementCriterion;
	class ElementRewards;
	class AdvancementTrigger;
	class CustomAdvancementCriterionConditions;

private:
	static HashSet<AdvancementElement*>* recipeUnlockingElements;

public:
	static HashSet<AdvancementElement*>* loadAdvancementFile(String filename, bool displayable);
	static void loadAdvancementElement(Collection<AdvancementElement*>* elements, String criterionName, JSONObject* json, bool displayable);
	static AdvancementElement::ElementRewards* loadRewards(JSONObject* json);
	static void resetRecipeUnlockingElements();
	static void loadRecipeUnlockingElements(JSONObject* json);

	/**
	 * Saving and writing all data into the given JSONObject.
	 */
	static void saveRecipeUnlockingElements(JSONObject* json);
	String key;
	String description;

protected:
	HashMap<String, AdvancementElement::ElementCriterion*>* criteria = nullptr;
	AdvancementElement::ElementRewards* rewards = nullptr;
	HashSet<HashSet<String>*>* requirements = nullptr;
	HashMap<String, AdvancementElement::ElementCriterion*>* unlockingCriteria = nullptr;
	HashSet<HashSet<String>*>* unlockingRequirements = nullptr;

public:
	bool completed = false;
	bool unlocked = false;
	AdvancementElement(String key, String description, Map<String, AdvancementElement::ElementCriterion*>* criteria,
		AdvancementElement::ElementRewards* rewards, Set<HashSet<String>*>* requirements,
		Map<String, AdvancementElement::ElementCriterion*>* unlockingCriteria, Set<HashSet<String>*>* unlockingRequirements);
	class AdvancementTrigger : public Object {
	public:
		class AdvancementTriggerConditionHandler;
		class ImpossibleTrigger;
		class InventoryChangedTrigger;
		class PlacedTileTrigger;
		class ItemUsedOnTileTrigger;

		class AdvancementTriggerConditionHandler : public Object {
		public:
			class AdvancementTriggerConditions;
			class AdvancementCriterionConditions;

			AdvancementTriggerConditionHandler();
			virtual AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions*
			createCriterionConditions(JSONObject* json) = 0;

			/**
			 * A condition carrier for the corresponding trigger.
			 */
			class AdvancementTriggerConditions : public Object {};

			class AdvancementCriterionConditions : public Object {
			public:
				class Rangeable;
				class ItemConditions;
				class LocationConditions;

				AdvancementCriterionConditions();
				class Rangeable : public Object {
				public:
					Object* min = nullptr;
					Object* max = nullptr;
					Rangeable(Object* min, Object* max);
					static bool isAbsent(AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::
							AdvancementCriterionConditions::Rangeable* rangeable);
					bool inRange(Object* value);
					String toString() override;
				};

				class ItemConditions : public Object {
				public:
					HashSet<String>* items = nullptr;

				private:
					AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable*
						count = nullptr;
					AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable*
						durability = nullptr;

				public:
					ItemConditions(Set<String>* items,
						AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::
							Rangeable* count,
						AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::
							Rangeable* durability);

					/**
					 * @param json The JSON object by the `item` key.
					 * @return `null` if the object is `null`.
					 */
					static AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::
						ItemConditions*
						getFromJson(JSONObject* json);
					bool matches(Item* item);
				};

				/**
				 * Tile location.
				 */
				class LocationConditions : public Object {
					HashSet<String>* tiles = nullptr;
					Integer level;
					Integer data;
					AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable*
						x = nullptr;
					AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable*
						y = nullptr;

				public:
					LocationConditions(Set<String>* tiles, Integer level, Integer data,
						AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::
							Rangeable* x,
						AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::
							Rangeable* y);
					static AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::
						LocationConditions*
						getFromJson(JSONObject* json);
					bool matches(Tile* tile, int data, int x, int y, int level);
				};
			};
		};

	private:
		// Used for threaded trigger handling.
		static Set<AdvancementElement::ElementCriterion*>* pendingCompletedCriteria;

	public:
		static void tick();

	private:
		static ExecutorService* executorService;

	public:
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler* conditions = nullptr;
		explicit AdvancementTrigger(AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler* conditions);

	private:
		static HashMap<String, AdvancementElement::AdvancementTrigger*>* triggers;

	public:
		static AdvancementElement::AdvancementTrigger* getTrigger(String key);
		HashSet<AdvancementElement::ElementCriterion*>* registeredCriteria = nullptr;
		virtual void register_(AdvancementElement::ElementCriterion* criterion);

	protected:
		/**
		 * This should be called by another thread if method `#singleThreadNeeded()` is not
		 * implemented to return true. If false, this should use `#pendingCompletedCriteria`
		 * to mark completed criteria instead of calling it directly as this method should be called
		 * by the global game tick updater to ensure the synchronization.
		 */
		virtual void trigger0(
			AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementTriggerConditions* conditions) = 0;

		/**
		 * @return `true` if this trigger implementation requires single thread as the global game tick updater.
		 */
		bool singleThreadNeeded();

	public:
		/**
		 * Triggering and checking passes by another thread.
		 */
		void trigger(AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementTriggerConditions* conditions);
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler* getConditions();

		/** Runs the static initializers of this class once. */
		static void initClass();
	};

	class ElementCriterion : public Object {
	public:
		AdvancementElement::AdvancementTrigger* trigger = nullptr;
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions* conditions = nullptr;
		AdvancementElement* element = nullptr;
		// #completionTime field here is used for statistics and debugging.
		LocalDateTime* completionTime = nullptr; // null if not completed.
		ElementCriterion(String trigger, JSONObject* conditions);
		void registerCriterion();
		bool isCompleted();
		LocalDateTime* getCompletionTime();

		/**
		 * Marking the criterion as completed if it has not already been completed.
		 * @param inLoad If this is `false`, triggers the status updater.
		 * @param completionTime The completion time. Using the current datetime if this is `null`.
		 */
		void markAsCompleted(bool inLoad, LocalDateTime* completionTime);
		void reset();
	};

	AdvancementElement::ElementRewards* getRewards();
	void markAsCompleted(bool inLoad);

protected:
	bool checkIsUnlocked();
	void registerUnlockingCriteria();
	void registerCriteria();

public:
	/**
	 * Warning: This method should be used carefully as this could impact
	 * the gaming experience deeply on the progress.
	 */
	void deregisterCriteria();
	bool isCompleted();
	bool isUnlocked();

	/**
	 * Is unlocked but not completed.
	 */
	bool isDisplayableAtStatus();
	int getNumCriteriaCompleted();
	int getTotalNumCriteria();
	bool shouldAllCriteriaBeCompleted();

protected:
	virtual bool isUnlockable();
	virtual bool checkIsCompleted();

public:
	/**
	 * Updating and refreshing by the data in this element.
	 */
	virtual void update();

protected:
	void sendRewards();

public:
	void reset();

protected:
	void reset(bool update);

public:
	/**
	 * Loading from a JSONObject of an element.
	 */
	void load(JSONObject* json);

	/**
	 * Saving and writing data to the root JSONObject
	 */
	void save(JSONObject* json);
	class ElementRewards : public Object {
		ArrayList<Item*>* items = nullptr;
		ArrayList<Recipe*>* recipes = nullptr;

	public:
		ElementRewards(ArrayList<Item*>* items, ArrayList<Recipe*>* recipes);
		ArrayList<Item*>* getItems();
		ArrayList<Recipe*>* getRecipe();
	};

	/** Runs the static initializers of this class once. */
	static void initClass();
};

class AdvancementElement::AdvancementTrigger::ImpossibleTrigger : public AdvancementElement::AdvancementTrigger {
public:
	class ImpossibleTriggerConditionHandler;

	static AdvancementElement::AdvancementTrigger::ImpossibleTrigger* INSTANCE;
	ImpossibleTrigger();
	void register_(AdvancementElement::ElementCriterion* criterion) override;
	void trigger0(
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementTriggerConditions* conditions) override;
	class ImpossibleTriggerConditionHandler : public AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler {
	public:
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions*
		createCriterionConditions(JSONObject* json) override;
	};

	/** Runs the static initializers of this class once. */
	static void initClass();
};

class AdvancementElement::AdvancementTrigger::InventoryChangedTrigger : public AdvancementElement::AdvancementTrigger {
public:
	class InventoryChangedTriggerConditionHandler;

	static AdvancementElement::AdvancementTrigger::InventoryChangedTrigger* INSTANCE;
	InventoryChangedTrigger();
	void trigger0(
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementTriggerConditions* conditions) override;

private:
	/**
	 * Checks whether the items satisfy all the conditions.
	 */
	static bool isConditionalMatched(ArrayList<Item*>* items,
		HashSet<
			AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions*>*
			itemConditions);

	/**
	 * Used by `#allMatch(Collection, Collection, HashMap)` for conditional check for each element.
	 */
	static bool isMatched(Item* item,
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions*
			itemConditions,
		String selectedItem);

	/**
	 * Checks whether each condition is satisfied by one of the items.
	 */
	static bool allMatch(Collection<Item*>* source,
		Collection<
			AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions*>*
			target,
		HashMap<AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions*,
			String>* selectedItems);
	static void getCombinations(List<List<String>*>* output, List<List<String>*>* matcher);
	static void helper(List<List<Integer>*>* output, List<Integer>* elementSizes, ArrayList<Integer>* buffer, int index);

public:
	class InventoryChangedTriggerConditionHandler : public AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler {
	public:
		class InventoryChangedTriggerConditions;
		class InventoryChangedCriterionConditions;

		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions*
		createCriterionConditions(JSONObject* json) override;
		class InventoryChangedTriggerConditions
			: public AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementTriggerConditions {
		public:
			ArrayList<Item*>* items = nullptr;
			int maxSlots = 0;
			explicit InventoryChangedTriggerConditions(Inventory* inventory);
		};

		class InventoryChangedCriterionConditions
			: public AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions {
		public:
			HashSet<AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::
					ItemConditions*>* items = nullptr;
			AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable*
				slotsEmpty = nullptr;
			AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable*
				slotsFull = nullptr;
			AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable*
				slotsOccupied = nullptr;
			InventoryChangedCriterionConditions(Set<AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::
														AdvancementCriterionConditions::ItemConditions*>* items,
				AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable*
					slotsEmpty,
				AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable*
					slotsFull,
				AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable*
					slotsOccupied);
		};
	};

	/** Runs the static initializers of this class once. */
	static void initClass();
};

class AdvancementElement::AdvancementTrigger::PlacedTileTrigger : public AdvancementElement::AdvancementTrigger {
public:
	class PlacedTileTriggerConditionHandler;

	static AdvancementElement::AdvancementTrigger::PlacedTileTrigger* INSTANCE;
	PlacedTileTrigger();
	void trigger0(
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementTriggerConditions* conditions) override;
	class PlacedTileTriggerConditionHandler : public AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler {
	public:
		class PlacedTileTriggerConditions;
		class PlacedTileCriterionConditions;

		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions*
		createCriterionConditions(JSONObject* json) override;
		class PlacedTileTriggerConditions
			: public AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementTriggerConditions {
		public:
			Item* item = nullptr;
			Tile* tile = nullptr;
			int data = 0;
			int x = 0;
			int y = 0;
			int level = 0;
			PlacedTileTriggerConditions(Item* item, Tile* tile, int data, int x, int y, int level);
		};

		class PlacedTileCriterionConditions
			: public AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions {
		public:
			String tile;
			AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions*
				item = nullptr;
			AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::LocationConditions*
				location = nullptr;
			Integer data;
			PlacedTileCriterionConditions(String tile,
				AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions*
					item,
				AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::
					LocationConditions* location,
				Integer data);
		};
	};

	/** Runs the static initializers of this class once. */
	static void initClass();
};

class AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger : public AdvancementElement::AdvancementTrigger {
public:
	class ItemUsedOnTileTriggerConditionHandler;

	static AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger* INSTANCE;
	ItemUsedOnTileTrigger();
	void trigger0(
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementTriggerConditions* conditions) override;
	class ItemUsedOnTileTriggerConditionHandler : public AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler {
	public:
		class ItemUsedOnTileTriggerConditions;
		class ItemUsedOnTileCriterionConditions;

		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions*
		createCriterionConditions(JSONObject* json) override;
		class ItemUsedOnTileTriggerConditions
			: public AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementTriggerConditions {
		public:
			Item* item = nullptr;
			Tile* tile = nullptr;
			int data = 0;
			int x = 0;
			int y = 0;
			int level = 0;
			ItemUsedOnTileTriggerConditions(Item* item, Tile* tile, int data, int x, int y, int level);
		};

		class ItemUsedOnTileCriterionConditions
			: public AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions {
		public:
			AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::LocationConditions*
				location = nullptr;
			AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions*
				item = nullptr;
			ItemUsedOnTileCriterionConditions(AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::
												  AdvancementCriterionConditions::LocationConditions* location,
				AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions*
					item);
		};
	};

	/** Runs the static initializers of this class once. */
	static void initClass();
};

class AdvancementElement::CustomAdvancementCriterionConditions
	: public AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions {
	AdvancementElement::AdvancementTrigger::ImpossibleTrigger::ImpossibleTriggerConditionHandler* outer;

public:
	CustomAdvancementCriterionConditions(
		AdvancementElement::AdvancementTrigger::ImpossibleTrigger::ImpossibleTriggerConditionHandler* outer);
};

} // namespace minicraft
