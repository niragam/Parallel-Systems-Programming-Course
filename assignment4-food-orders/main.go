package main

import (
	"context"
	"fmt"
	"log"
	"os"
	"os/signal"
	"sync"
	"sync/atomic"
	"syscall"
)

func main() {
	config, err := LoadConfig("config.json")
	if err != nil {
		log.Fatalf("Failed to load config: %v", err)
	}

	// Create a buffered channel for each producer.
	producerChans := make([]<-chan Order, 0, len(config.Producers))
	for _, pCfg := range config.Producers {
		ch := make(chan Order, pCfg.QueueSize)
		producerChans = append(producerChans, ch)
		go StartProducer(pCfg, ch)
	}

	mergedChan := fanIn(producerChans)

	// Create the work queues for each delivery zone.
	zones := make(map[string]chan Order)
	for _, z := range config.Zones {
		zones[z.Name] = make(chan Order, config.ZoneQueueSize)
	}

	// Start the zone managers and their worker token pools.
	var wgZones sync.WaitGroup
	var zonesDone atomic.Int32
	wgZones.Add(len(config.Zones))
	for _, z := range config.Zones {
		tokens := make(chan struct{}, z.Workers)
		go StartZoneManager(z.Name, zones[z.Name], tokens, &wgZones, len(config.Zones), &zonesDone)
	}

	// Start the central dispatcher.
	go StartDispatcher(mergedChan, zones, config.Routing, len(config.Producers))

	// Start the HTTP dashboard.
	ctx, cancel := context.WithCancel(context.Background())
	defer cancel()

	go StartHTTPServer(config.HTTPServerPort, ctx)
	fmt.Printf("HTTP server started on http://localhost:%d/orders\n", config.HTTPServerPort)

	// Listen for termination signals.
	sigCh := make(chan os.Signal, 1)
	signal.Notify(sigCh, syscall.SIGINT, syscall.SIGTERM)

	// Wait until all zones finish or a signal arrives.
	doneCh := make(chan struct{})
	go func() {
		wgZones.Wait()
		close(doneCh)
	}()

	select {
	case <-doneCh:
		fmt.Println("All zones finished processing.")
	case sig := <-sigCh:
		fmt.Printf("\nReceived signal %v, shutting down...\n", sig)
	}

	cancel()
	fmt.Println("Shutdown complete.")
}
