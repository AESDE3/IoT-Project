-- Create the table for the two prototype parking spaces.
CREATE TABLE parking_spots (
    spot_id INT PRIMARY KEY,          -- Two prototype spaces: 1 and 2
    is_occupied TINYINT(1) NOT NULL,  -- 0 = empty, 1 = occupied
    -- Automatically records when a space's status changes.
    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
);

-- Initial state for a fresh database; run this seed only once.
INSERT INTO parking_spots (spot_id, is_occupied) VALUES
(1, 0),
(2, 0);