package main

import (
	"encoding/json"
	"fmt"
	"os"
)

type Config struct {
	Producers      []ProducerConfig  `json:"Producers"`
	Zones          []ZoneConfig      `json:"Zones"`
	Routing        map[string]string `json:"Routing"`
	ZoneQueueSize  int               `json:"ZoneQueueSize"`
	HTTPServerPort int               `json:"HTTPServerPort"`
}

type ProducerConfig struct {
	Restaurant string `json:"Restaurant"`
	FoodType   string `json:"FoodType"`
	Orders     int    `json:"Orders"`
	QueueSize  int    `json:"QueueSize"`
}

type ZoneConfig struct {
	Name    string `json:"Name"`
	Workers int    `json:"Workers"`
}

func LoadConfig(filename string) (*Config, error) {
	file, err := os.Open(filename)
	if err != nil {
		return nil, fmt.Errorf("unable to open config file: %v", err)
	}
	defer file.Close()

	var config Config
	if err := json.NewDecoder(file).Decode(&config); err != nil {
		return nil, fmt.Errorf("unable to parse config file: %v", err)
	}

	// Ensure that every producer food type maps to a configured zone.
	for _, p := range config.Producers {
		if _, ok := config.Routing[p.FoodType]; !ok {
			return nil, fmt.Errorf("no routing rule for food type %q (used by %s)", p.FoodType, p.Restaurant)
		}
	}

	return &config, nil
}
