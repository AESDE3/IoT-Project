CREATE TABLE parking_spots (
    spot_id INT PRIMARY KEY,          -- Two prototype spaces: 1 and 2
    is_occupied TINYINT(1) NOT NULL,  -- 0 = empty, 1 = occupied
    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
);

INSERT INTO parking_spots (spot_id, is_occupied) VALUES
(1, 0),
(2, 0);