#include "x_state.h"

#include <godot_cpp/classes/engine.hpp>

void XState::_bind_methods() {
	// Note for future me: you MUST bind properties after the setters & getters
	// Getters and setters
	ClassDB::bind_method(D_METHOD("get_disabled"), &XState::get_disabled);
	ClassDB::bind_method(D_METHOD("set_disabled", "p_disabled"), &XState::set_disabled);
	ClassDB::bind_method(D_METHOD("get_debugged"), &XState::get_debugged);
	ClassDB::bind_method(D_METHOD("set_debugged", "p_debugged"), &XState::set_debugged);
	ClassDB::bind_method(D_METHOD("get_status"), &XState::get_status);
	ClassDB::bind_method(D_METHOD("set_status", "p_status"), &XState::set_status);
	// Properties
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "disabled"), "set_disabled", "get_disabled");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "debugged"), "set_debugged", "get_debugged");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "status"), "set_status", "get_status");
	// Main functions
	ClassDB::bind_method(D_METHOD("activate"), &XState::activate);
	// Callbacks
	GDVIRTUAL_BIND(_enter);
	GDVIRTUAL_BIND(_update, "_delta");
	GDVIRTUAL_BIND(_exit);
	// Signals
	ADD_SIGNAL(MethodInfo("entered"));
	ADD_SIGNAL(MethodInfo("activated"));
	ADD_SIGNAL(MethodInfo("exited"));
}

void XState::_validate_property(PropertyInfo &p_property) const {
	String name = p_property.name;
	// This hides the property from the editor
	if (name == "status") {
		p_property.usage = PROPERTY_USAGE_NO_EDITOR;
	}
}

// TODO add choice with _physics_process
void XState::_notification(int p_what) { 
	if (p_what == NOTIFICATION_ENTER_TREE) {
		enter_tree();
	}
	if (p_what == NOTIFICATION_PROCESS) {
		process();
	}
}

bool XState::is_root() const {
	return ( is_state_class(get_parent()->get_class()) ) ? false : true;
}

bool XState::is_state_class(const StringName p_class_name) const {
	return ( ClassDB::is_parent_class(p_class_name, "XState") );
}

bool XState::is_first_state_sibling() const {
	for (int i = 0; i < get_parent()->get_child_count(); i++) {
		if (get_parent()->get_child(i) == this) return true;
		else if (ClassDB::is_parent_class(get_parent()->get_child(i)->get_class(), "XState"))	return false;
	}
	return true;
}
XState* XState::get_first_state_child() const {
	for ( int i = 0; i < get_child_count(); i++ ) {
		if ( is_state_class( get_child(i)->get_class() ) ) return dynamic_cast<XState*>(get_child(i));
	}
	return nullptr;
}

XState* XState::get_inactive_ancestor() {
	if ( ! is_state_class(get_parent()->get_class()) ) return nullptr;
	XState* state_parent = dynamic_cast<XState*>(get_parent());
	if ( state_parent->status == INACTIVE ) return state_parent;
	return nullptr;
}

void XState::exit_all_active_children(Node* p_current_ancestor) {
	for ( int i = 0; i < p_current_ancestor->get_child_count(); i++ ) {
		if ( is_state_class(p_current_ancestor->get_child(i)->get_class()) ) {
			Node* current_child = p_current_ancestor->get_child(i);
			exit_all_active_children(current_child);
			dynamic_cast<XState*>(current_child)->exit();
		}
	}
}
void XState::mark_all_active_children_as_exiting(Node* p_current_ancestor) {
	for ( int i = 0; i < p_current_ancestor->get_child_count(); i++ ) {
		if ( is_state_class(p_current_ancestor->get_child(i)->get_class()) ) {
			Node* current_child = p_current_ancestor->get_child(i);
			exit_all_active_children(current_child);
			dynamic_cast<XState*>(current_child)->status = EXITING;
		}
	}
}

void XState::enter(){
	status = ACTIVE;
	GDVIRTUAL_CALL(_enter);
	emit_signal("entered");
}
void XState::exit(){
	GDVIRTUAL_CALL(_exit);
	status = INACTIVE;
	emit_signal("exited");
}

void XState::enter_tree(){
	// Returns if in editor instead of in game
	if ( Engine::get_singleton()->is_editor_hint() ) return;

	if (is_first_state_sibling()){
		if (is_root()) enter();
		else if (dynamic_cast<XState*>(get_parent())->status == ACTIVE) enter();
	}
}
void XState::process() {
	// Returns if in editor instead of in game
	if ( Engine::get_singleton()->is_editor_hint() ) return;

	double delta = get_process_delta_time();
	if (! disabled && status == ACTIVE) {
		GDVIRTUAL_CALL(_update, delta);
	}
}

XState::XState() {
	// Initialize any variables here.
	disabled = false;
	debugged = false;
	status = INACTIVE;
}

void XState::set_disabled(const double p_disabled) {
	disabled = p_disabled;
}
double XState::get_disabled() const { 
	return disabled;
}

void XState::set_debugged(const double p_debugged) {
	debugged = p_debugged;
}
double XState::get_debugged() const {
	return debugged;
}

void XState::set_status(const double p_status) {
	status = p_status;
}
double XState::get_status() const {
	return status;
}

void XState::activate() {
	if (! disabled && status == INACTIVE) {
		List<XState*> entering_list;

		// in entering_list add:
		// 1- all inactive ancestors
		XState* current_node = this->get_inactive_ancestor();
		Node* active_branch_ancestor = get_parent();
		while ( current_node ) {
			active_branch_ancestor = current_node->get_parent();
			entering_list.push_front( current_node );
			current_node = current_node->get_inactive_ancestor();
		}
		// 2- this
		entering_list.push_back(this);
		// 3- all first children from this
		current_node = get_first_state_child();
		while ( current_node != nullptr ) {
			entering_list.push_back(current_node);
			current_node = current_node->get_first_state_child();
		}

		// mark all former active states' status as EXITING
		mark_all_active_children_as_exiting(active_branch_ancestor);
		// exit the former active children from closest active ancestor
		exit_all_active_children(active_branch_ancestor);

		// mark all entering_list status as ENTERING
		for(XState* to_enter : entering_list){
			to_enter->status = ENTERING;
		}
		// enter all the listed states in entering_list
		for(XState* to_enter : entering_list){
			to_enter->enter();
		}

		emit_signal("activated");
	}
}
