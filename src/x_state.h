#pragma once

#include "godot_cpp/classes/node.hpp"
// The two following include are necessary to bind virtual function
#include <godot_cpp/core/binder_common.hpp>
#include <godot_cpp/core/gdvirtual.gen.inc>

using namespace godot;

class XState : public Node {
	GDCLASS(XState, Node)

protected:
	static void _bind_methods();
	void _validate_property(PropertyInfo &p_property) const;
	void _notification(int p_what);

private:
	// godot exported vars
	//
	bool disabled;
	bool debugged;

	// godot public vars (but not exported, hidden in _validate_property)
	//
	enum {INACTIVE, ENTERING, ACTIVE, EXITING};
	int status; //from the enum above
	
	/* private functions */
	bool is_root() const;
	bool is_state_class(const StringName p_class_name) const;
	bool is_first_state_sibling() const;
	XState* get_first_state_child() const;
	XState* get_inactive_ancestor();
	void exit_all_active_children(Node* p_current_ancestor);
	void mark_all_active_children_as_exiting(Node* p_current_ancestor);
	// Functions dealing with state change
	void enter();
	void exit();
	// those two are called from _notification() to avoid being overriden in gdscript
	void process();
	void enter_tree();

	/* Signals */
	// void emit_entered();

public:
	XState();
	~XState() override = default;

	/* Utility functions */
	void activate();

	/*  Getters ans Setters */
	void set_disabled(const double p_disabled);
	double get_disabled() const;
	void set_debugged(const double p_debugged);
	double get_debugged() const;
	void set_status(const double p_status);
	double get_status() const;

	/* Signals */
	
	/* Callbacks */
	// Called when the state enters; XState enters the root, then the children
	GDVIRTUAL0(_enter);
	// Called each frame if ACTIVE; XState updates the root, then the children
	GDVIRTUAL1(_update, double);
	// Called when the State exits; XState before_exits the children, then the root
	GDVIRTUAL0(_exit);
	/*
		virtual binding examples
		GDVIRTUAL3R_REQUIRED(int, _mix, GDExtensionPtr<AudioFrame>, float, int);
		GDVIRTUAL2(_set_parameter, const StringName &, const Variant &);
		GDVIRTUAL1(_set_paused, bool);
		GDVIRTUAL1RC(Variant, _get_script_method_argument_count, const StringName &);
		GDVIRTUAL1RC_REQUIRED(Dictionary, _get_method_info, const StringName &);
		GDVIRTUAL0(_tag_used_streams)
		GDVIRTUAL0RC(bool, _is_playing);
	*/
};
