package main

import (
	"context"
	"encoding/json"
	"fmt"
	"net/http"
)

// StartHTTPServer starts an HTTP server that displays the current orders.
func StartHTTPServer(port int, ctx context.Context) {
	mux := http.NewServeMux()

	mux.HandleFunc("/orders", func(w http.ResponseWriter, r *http.Request) {
		html := `
		<!DOCTYPE html>
		<html>
		<head><meta charset="utf-8"><title>Orders</title></head>
		<body>
		  <h1>Orders</h1>
		  <pre id="output"></pre>
		  <script>
		    let intervalId;
		    async function fetchOrders() {
		      try {
		        const res = await fetch('/orders/data');
		        const data = await res.json();
		        console.log('Fetched orders:', data);
		        const outputEl = document.getElementById('output');
		        outputEl.textContent = JSON.stringify(data, null, 2);
		        if (data.includes("DONE")) {
		          clearInterval(intervalId);
		          console.log("All done. Stopped fetching.");
		        }
		      } catch (err) {
		        console.error(err);
		      }
		    }
		    fetchOrders();
		    intervalId = setInterval(fetchOrders, 1000);
		  </script>
		</body>
		</html>
		`
		w.Header().Set("Content-Type", "text/html")
		fmt.Fprint(w, html)
	})

	mux.HandleFunc("/orders/data", func(w http.ResponseWriter, r *http.Request) {
		completedOrdersMu.Lock()
		snapshot := make([]Order, len(completedOrders))
		copy(snapshot, completedOrders)
		completedOrdersMu.Unlock()

		doneState := allDone.Load()

		var output []interface{}
		for _, o := range snapshot {
			entry := fmt.Sprintf("%s: %s %d", o.Restaurant, o.FoodType, o.OrderNumber)
			output = append(output, entry)
		}
		if doneState {
			output = append(output, "DONE")
		}

		w.Header().Set("Content-Type", "application/json")
		json.NewEncoder(w).Encode(output)
	})

	srv := &http.Server{
		Addr:    fmt.Sprintf(":%d", port),
		Handler: mux,
	}

	go func() {
		<-ctx.Done()
		srv.Shutdown(context.Background())
	}()

	if err := srv.ListenAndServe(); err != http.ErrServerClosed {
		fmt.Printf("HTTP server error: %v\n", err)
	}
}
