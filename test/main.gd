extends TestBase

var activated_signal_emitted := false
var entered_signal_emitted := false
var exited_signal_emitted := false
enum {INACTIVE, ENTERING, ACTIVE, EXITING};

func _ready():
	# First test the creations and activations
	var branch1 = XState.new()
	add_child(branch1)
	assert_equal(branch1.status, ACTIVE)

	var branch2 = XState.new()
	add_child(branch2)
	assert_equal(branch2.status, INACTIVE)

	branch2.activate()
	assert_equal(branch1.status, INACTIVE)
	assert_equal(branch2.status, ACTIVE)

	var branch11 = XState.new()
	branch1.add_child(branch11)
	var branch21 = XState.new()
	branch2.add_child(branch21)
	assert_equal(branch11.status, INACTIVE)
	assert_equal(branch21.status, ACTIVE)

	var branch12 = XState.new()
	branch1.add_child(branch12)
	var branch121 = XState.new()
	branch12.add_child(branch121)
	var branch122 = XState.new()
	branch12.add_child(branch122)
	branch11.activate()
	branch122.activate()
	assert_equal(branch11.status, INACTIVE)
	assert_equal(branch121.status, INACTIVE)
	assert_equal(branch122.status, ACTIVE)

	# Now, test the signals
	branch21.activated.connect(_on_activated)
	branch21.entered.connect(_on_entered)
	branch21.exited.connect(_on_exited)
	branch21.activate()
	branch1.activate()
	assert_equal(activated_signal_emitted, true)
	assert_equal(entered_signal_emitted, true)
	assert_equal(exited_signal_emitted, true)

	# exit
	exit_with_status()

func _on_activated():
	activated_signal_emitted = true

func _on_entered():
	entered_signal_emitted = true

func _on_exited():
	exited_signal_emitted = true