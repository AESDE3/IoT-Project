package com.example.iotparkingapp
import retrofit2.Retrofit
import retrofit2.converter.gson.GsonConverterFactory
import retrofit2.http.GET

//-----------------------//
// USED TO GET DATA      //
//-----------------------//
interface ParkingApi {

    @GET("api/spots") //ENDPOINT
    suspend fun getSpots(): List<ParkingSpot> //suspend = basically coroutine

    companion object {
        private const val BASE_URL = "TODO" //Laptop-server thingy address here

        val instance = Retrofit.Builder()
            .baseUrl(BASE_URL)
            .addConverterFactory(GsonConverterFactory.create())
            .build()
            .create(ParkingApi::class.java)
    }
}