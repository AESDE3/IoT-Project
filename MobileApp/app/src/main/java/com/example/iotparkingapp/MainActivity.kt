package com.example.iotparkingapp

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.Alignment
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Scaffold
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import com.example.iotparkingapp.ui.theme.IoTParkingAppTheme
import kotlinx.coroutines.delay
import retrofit2.HttpException
import java.io.IOException

private const val POLL_INTERVAL_MS = 1_000L

// Hosts the Compose UI and applies the app theme plus system-bar insets.
class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()
        setContent {
            IoTParkingAppTheme {
                Scaffold(modifier = Modifier.fillMaxSize()) { innerPadding ->
                    ParkingScreen(modifier = Modifier.padding(innerPadding))
                }
            }
        }
    }
}

// Fetches the latest spot states and displays the lot plus connection status.
@Composable
fun ParkingScreen(modifier: Modifier = Modifier) {
    // Compose observes these values and redraws the screen when they change.
    var spots by remember { mutableStateOf(emptyList<ParkingSpot>()) }
    var loadError by remember { mutableStateOf<String?>(null) }
    var isLoading by remember { mutableStateOf(true) }

    // Start with a request immediately, then poll again after each response.
    // LaunchedEffect cancels this loop automatically when the screen leaves composition.
    LaunchedEffect(Unit) {
        while (true) {
            try {
                spots = ParkingApi.instance.getSpots()
                loadError = null
            } catch (exception: IOException) {
                // Keep the last successful data visible and report network failures.
                loadError = exception.localizedMessage ?: "Could not connect to the server"
            } catch (exception: HttpException) {
                // Report unsuccessful HTTP responses, such as a server error.
                loadError = "Server returned HTTP ${exception.code()}"
            } finally {
                isLoading = false
            }
            delay(POLL_INTERVAL_MS)
        }
    }

    Column(
        modifier = modifier
            .fillMaxSize()
            .background(Color(0xFFF2F4F5))
            .verticalScroll(rememberScrollState())
            .padding(20.dp),
        verticalArrangement = Arrangement.spacedBy(20.dp)
    ) {
        Column(verticalArrangement = Arrangement.spacedBy(4.dp)) {
            Text(
                text = "PARKING MONITOR",
                style = MaterialTheme.typography.labelLarge,
                color = Color(0xFF52636B),
                fontWeight = FontWeight.Bold
            )
            Text(
                text = "Corner lot",
                style = MaterialTheme.typography.headlineLarge,
                color = Color(0xFF1C282E)
            )
            Text(
                text = "Two sensor-connected spaces",
                style = MaterialTheme.typography.bodyLarge,
                color = Color(0xFF52636B)
            )
        }

        val statusMessage = when {
            isLoading -> "Connecting to server..."
            loadError != null -> "Update failed: $loadError"
            else -> "Live | refreshes every second"
        }
        Text(
            text = statusMessage,
            style = MaterialTheme.typography.bodyMedium,
            color = if (loadError == null) Color(0xFF26734E) else Color(0xFF963F3F)
        )

        ParkingLot(spots)
    }
}

// Draws the fixed two-space prototype as a top-down corner of a parking lot.
@Composable
private fun ParkingLot(spots: List<ParkingSpot>) {
    val curbColor = Color(0xFFE2C779)

    Surface(
        modifier = Modifier.fillMaxWidth(),
        shape = RoundedCornerShape(24.dp),
        color = Color(0xFF343B40),
        shadowElevation = 6.dp
    ) {
        Column(
            modifier = Modifier.padding(16.dp),
            verticalArrangement = Arrangement.spacedBy(12.dp)
        ) {
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceBetween,
                verticalAlignment = Alignment.CenterVertically
            ) {
                Text(
                    text = "LOT A",
                    style = MaterialTheme.typography.titleMedium,
                    color = Color.White,
                    fontWeight = FontWeight.Bold
                )
                Text(
                    text = "CORNER VIEW",
                    style = MaterialTheme.typography.labelSmall,
                    color = Color(0xFFD2D8D9)
                )
            }

            Box(
                modifier = Modifier
                    .fillMaxWidth()
                    .height(5.dp)
                    .clip(RoundedCornerShape(50))
                    .background(curbColor)
            )

            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.spacedBy(10.dp)
            ) {
                Box(
                    modifier = Modifier
                        .width(5.dp)
                        .height(224.dp)
                        .clip(RoundedCornerShape(50))
                        .background(curbColor)
                )
                Row(
                    modifier = Modifier.weight(1f),
                    horizontalArrangement = Arrangement.spacedBy(10.dp)
                ) {
                    // Keep both prototype bays visible even if the API omits a row.
                    (1..2).forEach { spotId ->
                        val spot = spots.firstOrNull { it.spot_id == spotId }
                        ParkingBay(
                            spotId = spotId,
                            occupied = spot?.let { it.is_occupied == 1 },
                            modifier = Modifier.weight(1f)
                        )
                    }
                }
            }

            Box(
                modifier = Modifier
                    .fillMaxWidth()
                    .height(42.dp)
                    .clip(RoundedCornerShape(10.dp))
                    .background(Color(0xFF2A3034)),
                contentAlignment = Alignment.Center
            ) {
                Text(
                    text = "DRIVE AISLE",
                    style = MaterialTheme.typography.labelMedium,
                    color = Color(0xFFD2D8D9),
                    fontWeight = FontWeight.Bold
                )
            }
        }
    }
}

// Uses occupied = null for a spot missing from the latest API response.
@Composable
private fun ParkingBay(spotId: Int, occupied: Boolean?, modifier: Modifier = Modifier) {
    val shape = RoundedCornerShape(14.dp)
    val bayColor = when (occupied) {
        true -> Color(0xFF554040)
        false -> Color(0xFF354A40)
        null -> Color(0xFF41474B)
    }
    val statusText = when (occupied) {
        true -> "OCCUPIED"
        false -> "AVAILABLE"
        null -> "NO DATA"
    }
    val statusColor = when (occupied) {
        true -> Color(0xFF963F3F)
        false -> Color(0xFF26734E)
        null -> Color(0xFF626A6E)
    }

    Column(
        modifier = modifier
            .height(224.dp)
            .clip(shape)
            .background(bayColor)
            .border(1.dp, Color.White.copy(alpha = 0.75f), shape)
            .padding(10.dp),
        horizontalAlignment = Alignment.CenterHorizontally
    ) {
        Text(
            text = "BAY $spotId",
            style = MaterialTheme.typography.labelMedium,
            color = Color.White,
            fontWeight = FontWeight.Bold
        )

        Spacer(modifier = Modifier.weight(1f))

        when (occupied) {
            true -> MiniCar()
            false -> Text(
                text = "P",
                style = MaterialTheme.typography.displayMedium,
                color = Color.White.copy(alpha = 0.85f),
                fontWeight = FontWeight.Light
            )
            null -> Text(
                text = "?",
                style = MaterialTheme.typography.displayMedium,
                color = Color.White.copy(alpha = 0.6f),
                fontWeight = FontWeight.Light
            )
        }

        Spacer(modifier = Modifier.weight(1f))

        Surface(
            shape = RoundedCornerShape(50),
            color = statusColor
        ) {
            Text(
                text = statusText,
                modifier = Modifier.padding(horizontal = 10.dp, vertical = 6.dp),
                style = MaterialTheme.typography.labelSmall,
                color = Color.White,
                fontWeight = FontWeight.Bold
            )
        }
    }
}

// A small Compose drawing used to represent a car in an occupied bay.
@Composable
private fun MiniCar() {
    val shape = RoundedCornerShape(18.dp)

    Box(
        modifier = Modifier
            .width(58.dp)
            .height(100.dp)
            .clip(shape)
            .background(Color(0xFF9AD9E5))
            .border(2.dp, Color.White.copy(alpha = 0.85f), shape),
        contentAlignment = Alignment.Center
    ) {
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(vertical = 10.dp),
            horizontalAlignment = Alignment.CenterHorizontally,
            verticalArrangement = Arrangement.SpaceBetween
        ) {
            Box(
                modifier = Modifier
                    .width(36.dp)
                    .height(18.dp)
                    .clip(RoundedCornerShape(8.dp))
                    .background(Color(0xFF4A7582))
            )
            Text(
                text = "CAR",
                style = MaterialTheme.typography.labelSmall,
                color = Color(0xFF23434C),
                fontWeight = FontWeight.Bold
            )
            Box(
                modifier = Modifier
                    .width(36.dp)
                    .height(18.dp)
                    .clip(RoundedCornerShape(8.dp))
                    .background(Color(0xFF4A7582))
            )
        }
    }
}

